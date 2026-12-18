#include "MultiplayerBaseGameMode.h"

#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "MultiplayerBase.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameState.h"
#include "MultiplayerBaseHUD.h"
#include "MultiplayerBasePickup.h"
#include "Rules/SpawnRules.h"

namespace
{
	/** Where the pickup can lie on the grey map. Marked spots on the map replace these in T-7. */
	const FVector PickupSpots[] = {
		FVector(0, 0, 80), FVector(800, 0, 80), FVector(-800, 0, 80), FVector(0, 800, 80), FVector(0, -800, 80)};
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

	UE_LOG(LogMultiplayerBase, Log, TEXT("Spawned %s at %s"), *PlayerPawn->GetName(),
		*PlayerPawn->GetActorLocation().ToCompactString());
}

void AMultiplayerBaseGameMode::StartPlay()
{
	Super::StartPlay();
	SpawnPickup();
}

void AMultiplayerBaseGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceRound(DeltaSeconds, GetNumPlayers());
}

void AMultiplayerBaseGameMode::AdvanceRound(float DeltaSeconds, int32 Players)
{
	if (Round.Advance(DeltaSeconds, Players))
	{
		UE_LOG(LogMultiplayerBase, Log, TEXT("Round: %s"),
			*FRoundRules::Status(Round.Phase, Round.WholeSecondsLeft()));
		if (Round.Phase == ERoundPhase::Playing)
		{
			StartRound();
		}
	}

	if (AMultiplayerBaseGameState* State = GetGameState<AMultiplayerBaseGameState>())
	{
		State->Phase = Round.Phase;
		State->SecondsLeft = Round.WholeSecondsLeft();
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

void AMultiplayerBaseGameMode::MovePickup(AMultiplayerBasePickup* Pickup)
{
	// Away from every player and from where it was, so that it is never collected again on arrival.
	TArray<FVector> Occupied = {Pickup->GetActorLocation()};
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		Occupied.Add(It->GetActorLocation());
	}
	Pickup->SetActorLocation(PickupSpots[FSpawnRules::ChooseFarthest(PickupSpots, Occupied)]);
}

AMultiplayerBasePickup* AMultiplayerBaseGameMode::SpawnPickup()
{
	AMultiplayerBasePickup* Pickup =
		GetWorld()->SpawnActor<AMultiplayerBasePickup>(PickupSpots[0], FRotator::ZeroRotator);
	if (Pickup)
	{
		Pickup->OnTouched.AddUObject(this, &AMultiplayerBaseGameMode::HandlePickupTouched);
	}
	return Pickup;
}

void AMultiplayerBaseGameMode::HandlePickupTouched(AMultiplayerBasePickup* Pickup, APawn* Pawn)
{
	APlayerState* Scorer = Pawn->GetPlayerState();
	// No points outside the playing part of a round (FR-5.d).
	if (!Scorer || Round.Phase != ERoundPhase::Playing)
	{
		return;
	}
	Scorer->SetScore(Scorer->GetScore() + 1.0f);
	UE_LOG(LogMultiplayerBase, Log, TEXT("%s collected the pickup, score %d"), *Pawn->GetName(),
		FMath::RoundToInt32(Scorer->GetScore()));

	MovePickup(Pickup);
}
