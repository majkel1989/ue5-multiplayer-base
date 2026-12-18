#include "MultiplayerBaseGameMode.h"

#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "MultiplayerBase.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameState.h"
#include "MultiplayerBaseHUD.h"
#include "MultiplayerBasePickup.h"
#include "Misc/ConfigCacheIni.h"
#include "Rules/ScoreRules.h"
#include "Rules/SpawnRules.h"

namespace
{
	/** The spots on the grey map while nobody has marked any on it. */
	const FVector BuiltInSpots[] = {FVector(0, 0, 80), FVector(800, 0, 80), FVector(-800, 0, 80),
		FVector(0, 800, 80), FVector(0, -800, 80), FVector(800, 800, 80), FVector(-800, 800, 80),
		FVector(-800, -800, 80), FVector(800, -800, 80)};
} // namespace

AMultiplayerBaseGameMode::AMultiplayerBaseGameMode()
{
	DefaultPawnClass = AMultiplayerBaseCharacter::StaticClass();
	HUDClass = AMultiplayerBaseHUD::StaticClass();
	GameStateClass = AMultiplayerBaseGameState::StaticClass();
	PrimaryActorTick.bCanEverTick = true;
}

AActor* AMultiplayerBaseGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<APlayerStart*> Starts;
	TArray<FVector> StartLocations;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
		StartLocations.Add(It->GetActorLocation());
	}

	TArray<FVector> PlayerLocations;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		PlayerLocations.Add(It->GetActorLocation());
	}

	const int32 Chosen = FSpawnRules::ChooseFarthest(StartLocations, PlayerLocations);
	return Starts.IsValidIndex(Chosen) ? Starts[Chosen] : Super::ChoosePlayerStart_Implementation(Player);
}

bool AMultiplayerBaseGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	// The engine picks a spot when a player logs in; choose again from where players are at spawn time.
	return false;
}

void AMultiplayerBaseGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	if (AMultiplayerBaseCharacter* Character = Cast<AMultiplayerBaseCharacter>(PlayerPawn))
	{
		Character->SetRunSpeed(Settings.RunningSpeed * 100.0f);
	}

	UE_LOG(LogMultiplayerBase, Log, TEXT("Spawned %s at %s"), *PlayerPawn->GetName(),
		*PlayerPawn->GetActorLocation().ToCompactString());
}

void AMultiplayerBaseGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	TArray<FString> Problems;
	Settings = FMatchSettings::Read(
		[](const TCHAR* Name, FString& OutValue)
		{ return GConfig->GetString(TEXT("MultiplayerBase.Match"), Name, OutValue, GGameIni); },
		Problems);
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogMultiplayerBase, Warning, TEXT("%s"), *Problem);
	}
	UE_LOG(LogMultiplayerBase, Log, TEXT("Match: round %d s, %d pickups, %d points each, %d players, %g m/s"),
		Settings.RoundSeconds, Settings.PickupCount, Settings.PointsPerPickup, Settings.PlayerLimit,
		Settings.RunningSpeed);

	Round.PlayingLength = Settings.RoundSeconds;
	GameSession->MaxPlayers = Settings.PlayerLimit;
}

void AMultiplayerBaseGameMode::StartPlay()
{
	Super::StartPlay();

	// One floor spot stays free, so that a collected pickup has somewhere else to go, a boost included. High spots
	// do not add room: what lies up there comes down when it is collected.
	int32 Floor = 0;
	for (const FVector& Spot : PickupSpots())
	{
		Floor += FSpawnRules::IsHigh(Spot) ? 0 : 1;
	}
	const int32 Count = FMath::Min(Settings.PickupCount, FMath::Max(Floor - 1, 1));
	if (Count < Settings.PickupCount)
	{
		UE_LOG(LogMultiplayerBase, Warning, TEXT("The map has room for %d pickups, not %d"), Count,
			Settings.PickupCount);
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		SpawnPickup(FBoostRules::KindOfPickup(Index));
	}
}

void AMultiplayerBaseGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceRound(DeltaSeconds, GetNumPlayers());
}

void AMultiplayerBaseGameMode::Logout(AController* Exiting)
{
	AMultiplayerBaseGameState* State = GetGameState<AMultiplayerBaseGameState>();
	const APlayerState* Player = Exiting ? Exiting->PlayerState.Get() : nullptr;
	if (State && Player && Round.Phase != ERoundPhase::Waiting)
	{
		State->Departed.Add({Player->GetPlayerId(), FMath::RoundToInt32(Player->GetScore())});
		State->ForceNetUpdate();
		UE_LOG(LogMultiplayerBase, Log, TEXT("Player %d left during a round, score %d"), Player->GetPlayerId(),
			FMath::RoundToInt32(Player->GetScore()));
	}

	Super::Logout(Exiting);
}

void AMultiplayerBaseGameMode::AdvanceRound(float DeltaSeconds, int32 Players)
{
	const bool bChanged = Round.Advance(DeltaSeconds, Players);
	if (bChanged)
	{
		UE_LOG(LogMultiplayerBase, Log, TEXT("Round: %s"),
			*FRoundRules::Status(Round.Phase, Round.WholeSecondsLeft()));
		if (Round.Phase == ERoundPhase::Playing)
		{
			StartRound();
		}
	}

	for (TActorIterator<AMultiplayerBaseCharacter> It(GetWorld()); It; ++It)
	{
		// No boost runs on into the results or a new round.
		if (bChanged)
		{
			It->EndBoosts();
		}
		It->AdvanceBoosts(DeltaSeconds);
	}

	if (AMultiplayerBaseGameState* State = GetGameState<AMultiplayerBaseGameState>())
	{
		State->Phase = Round.Phase;
		State->SecondsLeft = Round.WholeSecondsLeft();
		if (bChanged)
		{
			// Who left is shown until the results have been seen.
			if (Round.Phase != ERoundPhase::Results)
			{
				State->Departed.Reset();
			}
			// Named once, from who is still in when play ends (FR-8).
			State->WinnerIds = Round.Phase == ERoundPhase::Results ? FScoreRules::Winners(State->ScoreEntries())
																   : TArray<int32>();
		}
	}
}

void AMultiplayerBaseGameMode::StartRound()
{
	if (const AGameStateBase* State = GetGameState<AGameStateBase>())
	{
		for (APlayerState* Player : State->PlayerArray)
		{
			if (Player)
			{
				Player->SetScore(0.0f);
				Player->ForceNetUpdate();
			}
		}
	}

	// A player already standing on a pickup would never touch it anew.
	for (TActorIterator<AMultiplayerBasePickup> It(GetWorld()); It; ++It)
	{
		TArray<AActor*> Standing;
		It->GetOverlappingActors(Standing, APawn::StaticClass());
		if (!Standing.IsEmpty())
		{
			MovePickup(*It);
		}
	}
}

TArray<FVector> AMultiplayerBaseGameMode::PickupSpots() const
{
	TArray<FVector> Spots;
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		Spots.Add(It->GetActorLocation());
	}
	// A map that marks only its platforms keeps the built-in floor spots.
	if (!Spots.ContainsByPredicate([](const FVector& Spot) { return !FSpawnRules::IsHigh(Spot); }))
	{
		Spots.Append(BuiltInSpots, UE_ARRAY_COUNT(BuiltInSpots));
	}
	return Spots;
}

bool AMultiplayerBaseGameMode::FindFreeSpot(TArray<FVector> Avoid, bool bMayBeHigh, FVector& OutSpot) const
{
	TArray<FVector> Taken;
	for (TActorIterator<AMultiplayerBasePickup> It(GetWorld()); It; ++It)
	{
		Taken.Add(It->GetActorLocation());
	}
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		Avoid.Add(It->GetActorLocation());
	}

	const TArray<FVector> Spots = PickupSpots();
	const int32 Chosen = FSpawnRules::ChoosePickupSpot(Spots, Taken, Avoid, bMayBeHigh);
	if (!Spots.IsValidIndex(Chosen))
	{
		return false;
	}
	OutSpot = Spots[Chosen];
	return true;
}

void AMultiplayerBaseGameMode::MovePickup(AMultiplayerBasePickup* Pickup)
{
	// Its own spot counts as taken, so it always reappears elsewhere.
	FVector Spot;
	if (FindFreeSpot({Pickup->GetActorLocation()}, Pickup->GetBoost() == EBoost::None, Spot))
	{
		Pickup->SetActorLocation(Spot);
	}
}

AMultiplayerBasePickup* AMultiplayerBaseGameMode::SpawnPickup(EBoost Boost)
{
	FVector Spot;
	// Boosts stay on the floor: the jump boost is what gets a player up (FR-12.b).
	if (!FindFreeSpot({}, Boost == EBoost::None, Spot))
	{
		return nullptr;
	}
	AMultiplayerBasePickup* Pickup = GetWorld()->SpawnActor<AMultiplayerBasePickup>(Spot, FRotator::ZeroRotator);
	if (Pickup)
	{
		Pickup->SetBoost(Boost);
		Pickup->OnTouched.AddUObject(this, &AMultiplayerBaseGameMode::HandlePickupTouched);
	}
	return Pickup;
}

void AMultiplayerBaseGameMode::HandlePickupTouched(AMultiplayerBasePickup* Pickup, APawn* Pawn)
{
	APlayerState* Scorer = Pawn->GetPlayerState();
	// No points outside the playing part of a round (FR-5.d). Two touches can arrive from one move; the first
	// one moves the pickup away, so the second no longer reaches it (FR-5.b).
	if (!Scorer || Round.Phase != ERoundPhase::Playing || !Pickup->IsTouching(*Pawn))
	{
		return;
	}
	Scorer->SetScore(Scorer->GetScore() + Settings.PointsPerPickup);
	// The engine sends player states only once a second; a score is wanted on every screen at once (FR-7.b).
	Scorer->ForceNetUpdate();
	UE_LOG(LogMultiplayerBase, Log, TEXT("%s collected the pickup, score %d"), *Pawn->GetName(),
		FMath::RoundToInt32(Scorer->GetScore()));

	if (AMultiplayerBaseCharacter* Character = Cast<AMultiplayerBaseCharacter>(Pawn))
	{
		Character->GrantBoost(Pickup->GetBoost());
	}

	MovePickup(Pickup);
}
