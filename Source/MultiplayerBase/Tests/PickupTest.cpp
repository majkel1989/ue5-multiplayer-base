#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameSession.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/ScopeExit.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseGameState.h"
#include "MultiplayerBaseHUD.h"
#include "MultiplayerBaseMovement.h"
#include "MultiplayerBasePickup.h"
#include "Rules/ScoreRules.h"
#include "Rules/SpawnRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** A world that is playing, so that moving actors raises overlaps as in the game. */
	struct FPlayingWorld
	{
		UWorld* World;

		FPlayingWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->GetWorldSettings()->NotifyBeginPlay();
		}

		~FPlayingWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		AMultiplayerBaseCharacter* SpawnPlayer(const FVector& Location) const
		{
			AMultiplayerBaseCharacter* Character =
				World->SpawnActor<AMultiplayerBaseCharacter>(Location, FRotator::ZeroRotator);
			Character->SetPlayerState(World->SpawnActor<APlayerState>());
			return Character;
		}

		TArray<FVector> PickupLocations() const
		{
			TArray<FVector> Locations;
			for (TActorIterator<AMultiplayerBasePickup> It(World); It; ++It)
			{
				Locations.Add(It->GetActorLocation());
			}
			return Locations;
		}
	};

	/** No two of the locations are close enough to be one spot. */
	bool AllApart(const TArray<FVector>& Locations)
	{
		for (int32 First = 0; First < Locations.Num(); ++First)
		{
			for (int32 Second = First + 1; Second < Locations.Num(); ++Second)
			{
				if (FVector::Dist(Locations[First], Locations[Second]) < 200.0)
				{
					return false;
				}
			}
		}
		return true;
	}
} // namespace

// FR-5: a started game has five pickups on different spots, and every player gets the screen that shows the scores.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupStartTest, "MultiplayerBase.Pickup.FiveWhenPlayStarts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupStartTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	GameMode->StartPlay();

	const TArray<FVector> Pickups = Playing.PickupLocations();
	TestEqual(TEXT("pickups"), Pickups.Num(), 5);
	TestTrue(TEXT("each on its own spot"), AllApart(Pickups));
	TestTrue(TEXT("the score screen is used"), GameMode->HUDClass == AMultiplayerBaseHUD::StaticClass());
	return true;
}

// FR-5.a: touching a pickup gives one point and the pickup reappears elsewhere.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupAwardTest, "MultiplayerBase.Pickup.TouchScoresAndMoves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupAwardTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	AMultiplayerBasePickup* Pickup = GameMode->SpawnPickup();
	if (!TestNotNull(TEXT("a pickup is spawned"), Pickup))
	{
		return false;
	}
	TestTrue(TEXT("replicates"), Pickup->GetIsReplicated());
	TestTrue(TEXT("replicates movement"), Pickup->IsReplicatingMovement());
	GameMode->AdvanceRound(0.0f, FRoundRules::MinPlayers);

	AMultiplayerBaseCharacter* First = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	AMultiplayerBaseCharacter* Second = Playing.SpawnPlayer(FVector(-3000, -3000, 100));

	const FVector Before = Pickup->GetActorLocation();
	First->SetActorLocation(Before);
	TestEqual(TEXT("the toucher scores one"), First->GetPlayerState()->GetScore(), 1.0f);
	TestEqual(TEXT("the other player does not"), Second->GetPlayerState()->GetScore(), 0.0f);
	TestTrue(TEXT("the pickup is elsewhere"), FVector::Dist(Before, Pickup->GetActorLocation()) > 200.0);

	Second->SetActorLocation(Pickup->GetActorLocation());
	TestEqual(TEXT("it can be collected again"), Second->GetPlayerState()->GetScore(), 1.0f);
	TestEqual(TEXT("the first score stays"), First->GetPlayerState()->GetScore(), 1.0f);
	return true;
}

// FR-5.a: pickups lie only on the spots marked on the map, and a collected one moves to a free one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSpotsTest, "MultiplayerBase.Pickup.OnlyOnMarkedSpots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupSpotsTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	TArray<FVector> Marked;
	for (const double X : {-900.0, -600.0, -300.0, 0.0, 300.0, 600.0})
	{
		Marked.Add(FVector(X, 400, 80));
		Playing.World->SpawnActor<ATargetPoint>(Marked.Last(), FRotator::ZeroRotator);
	}
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	GameMode->StartPlay();
	GameMode->AdvanceRound(0.0f, FRoundRules::MinPlayers);

	const auto OnMarkedSpots = [&Marked](const TArray<FVector>& Locations)
	{
		return !Locations.ContainsByPredicate([&Marked](const FVector& Location)
			{ return !Marked.Contains(Location); });
	};
	TestEqual(TEXT("five pickups on six spots"), Playing.PickupLocations().Num(), 5);
	TestTrue(TEXT("on marked spots"), OnMarkedSpots(Playing.PickupLocations()));

	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	Player->SetActorLocation(TActorIterator<AMultiplayerBasePickup>(Playing.World)->GetActorLocation());

	TestEqual(TEXT("one point"), Player->GetPlayerState()->GetScore(), 1.0f);
	TestTrue(TEXT("still on marked spots"), OnMarkedSpots(Playing.PickupLocations()));
	TestTrue(TEXT("no two on one spot"), AllApart(Playing.PickupLocations()));
	return true;
}

// FR-12.b: two high spots on the map get plain pickups. Boosts stay on the floor, so the jump boost can always
// be had, and the built-in floor spots are used as long as the map marks no floor spot of its own.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupHighTest, "MultiplayerBase.Pickup.SomeLieHigh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupHighTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	for (const double Side : {-450.0, 450.0})
	{
		Playing.World->SpawnActor<ATargetPoint>(FVector(Side, Side, 230), FRotator::ZeroRotator);
	}
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	// More than the map has room for: one floor spot must stay free for a boost to move to.
	GameMode->Settings.PickupCount = 50;
	AddExpectedMessage(TEXT("room for"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	GameMode->StartPlay();
	GameMode->AdvanceRound(0.0f, 2);

	const auto CheckPlaces = [this, &Playing]()
	{
		int32 High = 0;
		int32 Total = 0;
		for (TActorIterator<AMultiplayerBasePickup> It(Playing.World); It; ++It, ++Total)
		{
			if (FSpawnRules::IsHigh(It->GetActorLocation()))
			{
				++High;
				TestTrue(TEXT("no boost lies high"), It->GetBoost() == EBoost::None);
			}
		}
		TestEqual(TEXT("one fewer than the nine floor spots"), Total, 8);
		TestEqual(TEXT("both high spots are in use"), High, 2);
		TestTrue(TEXT("no two on one spot"), AllApart(Playing.PickupLocations()));
	};
	CheckPlaces();

	// Every pickup in turn: each still finds somewhere to go.
	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	for (TActorIterator<AMultiplayerBasePickup> It(Playing.World); It; ++It)
	{
		const FVector Before = It->GetActorLocation();
		Player->SetActorLocation(Before);
		TestTrue(TEXT("a collected pickup moves"), FVector::Dist(Before, It->GetActorLocation()) > 100.0);
		Player->SetActorLocation(FVector(3000, 3000, 100));
	}
	CheckPlaces();
	return true;
}

namespace
{
	/** An engine cube, for a floor or a platform of the given size. */
	void SpawnBlock(UWorld* World, const FVector& Center, const FVector& Scale)
	{
		AStaticMeshActor* Block = World->SpawnActor<AStaticMeshActor>(Center, FRotator::ZeroRotator);
		UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Block->SetActorScale3D(Scale);
	}
} // namespace

// FR-12.b: with the platform and the spot of the owner guide, running and jumping reaches the pickup only with the
// jump boost. Real movement, taking off from many distances.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupReachTest, "MultiplayerBase.Pickup.HighOneNeedsTheJumpBoost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupReachTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	SpawnBlock(Playing.World, FVector(0, 0, -50), FVector(30, 30, 1));
	SpawnBlock(Playing.World, FVector(0, 0, 75), FVector(3, 3, 1.5));
	const AMultiplayerBasePickup* Pickup =
		Playing.World->SpawnActor<AMultiplayerBasePickup>(FVector(0, 0, 230), FRotator::ZeroRotator);

	// One run at the platform, jumping at JumpAt; true when the player touched the pickup.
	const auto Reaches = [&Playing, Pickup](EBoost Boost, double JumpAt)
	{
		AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(-700, 0, 100));
		Player->GetCharacterMovement()->bRunPhysicsWithNoController = true;
		Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Player->GrantBoost(Boost);
		bool bTouched = false;
		for (int32 Frame = 0; Frame < 180 && !bTouched; ++Frame)
		{
			const double X = Player->GetActorLocation().X;
			// Stop over the middle, so that a jump that clears the edge does not carry past.
			if (X < 0.0)
			{
				Player->AddMovementInput(FVector::ForwardVector);
			}
			if (X >= JumpAt)
			{
				Player->Jump();
			}
			++GFrameCounter;
			Playing.World->Tick(LEVELTICK_All, 1.0f / 60.0f);
			bTouched = Pickup->IsTouching(*Player);
		}
		Player->Destroy();
		return bTouched;
	};

	int32 Normal = 0;
	int32 Boosted = 0;
	for (double JumpAt = -600.0; JumpAt <= -180.0; JumpAt += 30.0)
	{
		Normal += Reaches(EBoost::None, JumpAt) ? 1 : 0;
		Normal += Reaches(EBoost::Speed, JumpAt) ? 1 : 0;
		Boosted += Reaches(EBoost::Jump, JumpAt) ? 1 : 0;
	}
	TestEqual(TEXT("never without the jump boost"), Normal, 0);
	TestTrue(TEXT("with the jump boost"), Boosted > 0);
	return true;
}

// FR-5.b: when two players touch the same pickup in the same moment, exactly one scores.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupTwoTouchesTest, "MultiplayerBase.Pickup.TwoTouchesOneFrameOnePoint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupTwoTouchesTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	AMultiplayerBasePickup* Pickup = GameMode->SpawnPickup();
	if (!TestNotNull(TEXT("a pickup is spawned"), Pickup))
	{
		return false;
	}
	GameMode->AdvanceRound(0.0f, FRoundRules::MinPlayers);

	// Both stand on one place, and the pickup arrives there: one move, two touches in the same frame.
	const FVector Together(3000, 3000, 100);
	const APlayerState* First = Playing.SpawnPlayer(Together)->GetPlayerState();
	const APlayerState* Second = Playing.SpawnPlayer(Together)->GetPlayerState();
	Pickup->SetActorLocation(Together);

	TestEqual(TEXT("exactly one point between them"), First->GetScore() + Second->GetScore(), 1.0f);
	TestTrue(TEXT("the pickup moved away"), FVector::Dist(Together, Pickup->GetActorLocation()) > 200.0);
	return true;
}

// FR-10.a, FR-10.b: what the host's config file says is what the game is played with.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchConfigTest, "MultiplayerBase.Match.ConfigReachesTheGame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMatchConfigTest::RunTest(const FString& Parameters)
{
	const TCHAR* Section = TEXT("MultiplayerBase.Match");
	const TPair<const TCHAR*, const TCHAR*> Values[] = {{TEXT("RoundSeconds"), TEXT("60")},
		{TEXT("PickupCount"), TEXT("3")}, {TEXT("PointsPerPickup"), TEXT("2")}, {TEXT("PlayerLimit"), TEXT("9")},
		{TEXT("RunningSpeed"), TEXT("9")}};

	TMap<FString, FString> Previous;
	for (const auto& Value : Values)
	{
		FString Old;
		if (GConfig->GetString(Section, Value.Key, Old, GGameIni))
		{
			Previous.Add(Value.Key, Old);
		}
		GConfig->SetString(Section, Value.Key, Value.Value, GGameIni);
	}
	ON_SCOPE_EXIT
	{
		for (const auto& Value : Values)
		{
			if (const FString* Old = Previous.Find(Value.Key))
			{
				GConfig->SetString(Section, Value.Key, **Old, GGameIni);
			}
			else
			{
				GConfig->RemoveKey(Section, Value.Key, GGameIni);
			}
		}
	};
	// The one out-of-range value: nine players.
	AddExpectedError(TEXT("PlayerLimit"), EAutomationExpectedErrorFlags::Contains, 1);

	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	FString Error;
	GameMode->InitGame(TEXT("Test"), FString(), Error);
	GameMode->StartPlay();
	const AMultiplayerBaseGameState* State = Playing.World->GetGameState<AMultiplayerBaseGameState>();
	if (!TestNotNull(TEXT("the round is published"), State) || !TestNotNull(TEXT("a session"), GameMode->GameSession.Get()))
	{
		return false;
	}

	TestEqual(TEXT("player limit falls back"), GameMode->GameSession->MaxPlayers, 4);
	TestEqual(TEXT("pickups"), Playing.PickupLocations().Num(), 3);

	GameMode->AdvanceRound(0.0f, 2);
	TestEqual(TEXT("round length"), State->SecondsLeft, 60);

	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	GameMode->SetPlayerDefaults(Player);
	TestEqual(TEXT("running speed"), Player->GetCharacterMovement()->MaxWalkSpeed, 900.0f);
	Player->SetActorLocation(TActorIterator<AMultiplayerBasePickup>(Playing.World)->GetActorLocation());
	TestEqual(TEXT("points per pickup"), Player->GetPlayerState()->GetScore(), 2.0f);
	return true;
}

// FR-5.d: pickups give no points outside the playing part of a round. FR-6.a: a new round resets the scores.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupRoundTest, "MultiplayerBase.Pickup.PointsOnlyWhilePlaying",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupRoundTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	AMultiplayerBasePickup* Pickup = GameMode->SpawnPickup();
	const AMultiplayerBaseGameState* State = Playing.World->GetGameState<AMultiplayerBaseGameState>();
	if (!TestNotNull(TEXT("a pickup is spawned"), Pickup) || !TestNotNull(TEXT("the round is published"), State))
	{
		return false;
	}
	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));

	const FVector Before = Pickup->GetActorLocation();
	Player->SetActorLocation(Before);
	TestEqual(TEXT("no point while waiting"), Player->GetPlayerState()->GetScore(), 0.0f);
	TestEqual(TEXT("the pickup stays"), Pickup->GetActorLocation(), Before);

	// The player still stands on the pickup, which would otherwise never be touched anew.
	GameMode->AdvanceRound(0.0f, 2);
	TestTrue(TEXT("playing"), State->Phase == ERoundPhase::Playing);
	TestEqual(TEXT("the time is published"), State->SecondsLeft, 180);
	TestTrue(TEXT("the pickup moved off the player"), FVector::Dist(Before, Pickup->GetActorLocation()) > 200.0);
	Player->SetActorLocation(Pickup->GetActorLocation());
	TestEqual(TEXT("a point while playing"), Player->GetPlayerState()->GetScore(), 1.0f);

	GameMode->AdvanceRound(FRoundRules::PlayingSeconds, 2);
	TestTrue(TEXT("results"), State->Phase == ERoundPhase::Results);
	Player->SetActorLocation(FVector(3000, 3000, 100));
	Player->SetActorLocation(Pickup->GetActorLocation());
	TestEqual(TEXT("no point on the results, and the score stays"), Player->GetPlayerState()->GetScore(), 1.0f);

	Player->SetActorLocation(FVector(3000, 3000, 100));
	GameMode->AdvanceRound(FRoundRules::ResultsSeconds, 2);
	TestEqual(TEXT("a new round starts at zero"), Player->GetPlayerState()->GetScore(), 0.0f);
	return true;
}

// FR-12.a: a boost pickup gives its point and a timed boost to whoever touched it, and to nobody else.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupBoostTest, "MultiplayerBase.Pickup.GivesATimedBoost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupBoostTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	AMultiplayerBasePickup* Speed = GameMode->SpawnPickup(EBoost::Speed);
	AMultiplayerBasePickup* Jump = GameMode->SpawnPickup(EBoost::Jump);
	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	AMultiplayerBaseCharacter* Other = Playing.SpawnPlayer(FVector(-3000, -3000, 100));

	const auto MaxSpeed = [](const AMultiplayerBaseCharacter* Character)
	{
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		return Character->GetCharacterMovement()->GetMaxSpeed();
	};
	const auto TakeOff = [](const AMultiplayerBaseCharacter* Character)
	{
		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		Movement->SetMovementMode(MOVE_Walking);
		Movement->Velocity = FVector::ZeroVector;
		Movement->DoJump(false, 0.0f);
		return static_cast<float>(Movement->Velocity.Z);
	};
	const float NormalSpeed = MaxSpeed(Player);
	const float NormalJump = TakeOff(Player);

	Player->SetActorLocation(Speed->GetActorLocation());
	TestEqual(TEXT("no boost while waiting"), MaxSpeed(Player), NormalSpeed);
	Player->SetActorLocation(FVector(3000, 3000, 100));

	GameMode->AdvanceRound(0.0f, 2);
	Player->SetActorLocation(Speed->GetActorLocation());
	TestEqual(TEXT("the point comes with it"), Player->GetPlayerState()->GetScore(), 1.0f);
	TestEqual(TEXT("faster"), MaxSpeed(Player), NormalSpeed * FBoostRules::SpeedFactor);
	TestEqual(TEXT("no higher"), TakeOff(Player), NormalJump);
	TestEqual(TEXT("the other player is no faster"), MaxSpeed(Other), NormalSpeed);

	GameMode->AdvanceRound(FBoostRules::Seconds / 2.0f, 2);
	Player->SetActorLocation(Jump->GetActorLocation());
	TestEqual(TEXT("higher"), TakeOff(Player), NormalJump * FBoostRules::JumpFactor);
	TestEqual(TEXT("still faster"), MaxSpeed(Player), NormalSpeed * FBoostRules::SpeedFactor);

	GameMode->AdvanceRound(FBoostRules::Seconds / 2.0f, 2);
	TestEqual(TEXT("the speed boost ended by itself"), MaxSpeed(Player), NormalSpeed);
	TestEqual(TEXT("the jump boost goes on"), TakeOff(Player), NormalJump * FBoostRules::JumpFactor);

	GameMode->AdvanceRound(FRoundRules::PlayingSeconds - FBoostRules::Seconds, 2);
	TestEqual(TEXT("over on the results"), TakeOff(Player), NormalJump);
	return true;
}

// FR-12.a: a boost that still has time left ends when play does.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupBoostRoundTest, "MultiplayerBase.Pickup.BoostEndsWithThePlay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupBoostRoundTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	const AMultiplayerBasePickup* Speed = GameMode->SpawnPickup(EBoost::Speed);
	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	const UMultiplayerBaseMovement* Movement = Player->GetBoostMovement();

	GameMode->AdvanceRound(0.0f, 2);
	GameMode->AdvanceRound(FRoundRules::PlayingSeconds - 1.0f, 2);
	Player->SetActorLocation(Speed->GetActorLocation());
	TestEqual(TEXT("boosted in the last second"), Movement->BoostsInUse(), static_cast<uint8>(EBoost::Speed));
	GameMode->AdvanceRound(1.0f, 2);
	TestEqual(TEXT("not on the results"), Movement->BoostsInUse(), 0);
	return true;
}

// FR-12.d: each kind of pickup has its own shape and its own colour.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupLooksTest, "MultiplayerBase.Pickup.KindsLookDifferent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupLooksTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	TSet<const UStaticMesh*> Shapes;
	TSet<FString> Colours;
	for (const EBoost Boost : {EBoost::None, EBoost::Speed, EBoost::Jump})
	{
		AMultiplayerBasePickup* Pickup = Playing.World->SpawnActor<AMultiplayerBasePickup>();
		Pickup->SetBoost(Boost);
		const UStaticMeshComponent* Shape = Pickup->FindComponentByClass<UStaticMeshComponent>();
		FLinearColor Colour;
		if (!TestNotNull(TEXT("has a mesh"), Shape->GetStaticMesh().Get()) ||
			!TestTrue(TEXT("has a colour"), Shape->GetMaterial(0)->GetVectorParameterValue(TEXT("Color"), Colour)))
		{
			return false;
		}
		Shapes.Add(Shape->GetStaticMesh());
		Colours.Add(Colour.ToString());
	}
	TestEqual(TEXT("shapes"), Shapes.Num(), 3);
	TestEqual(TEXT("colours"), Colours.Num(), 3);
	return true;
}

// FR-8.a: the host names the winner when play ends. A leader who left before that cannot win.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundWinnerTest, "MultiplayerBase.Round.DepartedLeaderDoesNotWin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundWinnerTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	const AMultiplayerBaseGameState* State = Playing.World->GetGameState<AMultiplayerBaseGameState>();
	if (!TestNotNull(TEXT("the round is published"), State))
	{
		return false;
	}
	APlayerState* Leader = Playing.SpawnPlayer(FVector(3000, 3000, 100))->GetPlayerState();
	APlayerState* Second = Playing.SpawnPlayer(FVector(3500, 3000, 100))->GetPlayerState();
	APlayerState* Third = Playing.SpawnPlayer(FVector(4000, 3000, 100))->GetPlayerState();
	Leader->SetPlayerId(1);
	Second->SetPlayerId(2);
	Third->SetPlayerId(3);

	GameMode->AdvanceRound(0.0f, 3);
	TestTrue(TEXT("no winner while playing"), State->WinnerIds.IsEmpty());
	Leader->SetScore(5.0f);
	Second->SetScore(3.0f);
	Third->SetScore(1.0f);
	Leader->Destroy();

	GameMode->AdvanceRound(FRoundRules::PlayingSeconds, 2);
	TestTrue(TEXT("the best of those still in wins"), State->WinnerIds == TArray<int32>{2});

	GameMode->AdvanceRound(FRoundRules::ResultsSeconds, 2);
	TestTrue(TEXT("a new round has no winner yet"), State->WinnerIds.IsEmpty());
	return true;
}

// FR-9.a: who leaves during a round stays on the scoreboard until the next one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundLeaverTest, "MultiplayerBase.Round.LeaverStaysOnTheScoreboard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundLeaverTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	const AMultiplayerBaseGameState* State = Playing.World->GetGameState<AMultiplayerBaseGameState>();
	if (!TestNotNull(TEXT("the round is published"), State))
	{
		return false;
	}
	const auto Join = [&Playing](int32 Id)
	{
		APlayerController* Controller = Playing.World->SpawnActor<APlayerController>();
		// The engine gives a new controller its player state.
		Controller->PlayerState->SetPlayerId(Id);
		return Controller;
	};
	const auto Leave = [GameMode](APlayerController* Controller)
	{
		GameMode->Logout(Controller);
		Controller->PlayerState->Destroy();
	};
	Join(1);
	APlayerController* Second = Join(2);

	Leave(Join(3));
	TestTrue(TEXT("leaving before a round leaves no line"), State->Departed.IsEmpty());

	GameMode->AdvanceRound(0.0f, 2);
	Second->PlayerState->SetScore(3.0f);
	GameMode->Logout(Second);
	TestEqual(TEXT("listed once while still being removed"), State->ScoreEntries().Num(), 2);
	Second->PlayerState->Destroy();

	const auto SecondLine = [State]()
	{
		const TArray<FString> Lines = FScoreRules::Lines(State->ScoreEntries());
		return Lines.Num() == 2 ? Lines[1] : FString();
	};
	TestEqual(TEXT("shown as left"), SecondLine(), FString(TEXT("Player 2: 3 (left)")));

	GameMode->AdvanceRound(FRoundRules::PlayingSeconds, 1);
	TestTrue(TEXT("cannot win"), State->WinnerIds == TArray<int32>{1});
	TestEqual(TEXT("still listed on the results"), SecondLine(), FString(TEXT("Player 2: 3 (left)")));

	GameMode->AdvanceRound(FRoundRules::ResultsSeconds, 1);
	TestTrue(TEXT("gone when the game waits again"), State->Departed.IsEmpty());
	return true;
}

// FR-5.c: a client's copy of a pickup awards nothing. The two-machine proof is T-5.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupAuthorityTest, "MultiplayerBase.Pickup.ClientCopyDoesNotAward",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupAuthorityTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	AMultiplayerBasePickup* Pickup = GameMode->SpawnPickup();
	if (!TestNotNull(TEXT("a pickup is spawned"), Pickup))
	{
		return false;
	}
	AMultiplayerBaseCharacter* Player = Playing.SpawnPlayer(FVector(3000, 3000, 100));
	GameMode->AdvanceRound(0.0f, FRoundRules::MinPlayers);

	Pickup->SetRole(ROLE_SimulatedProxy);
	const FVector Before = Pickup->GetActorLocation();
	Player->SetActorLocation(Before);

	TestEqual(TEXT("no point"), Player->GetPlayerState()->GetScore(), 0.0f);
	TestEqual(TEXT("the pickup stays"), Pickup->GetActorLocation(), Before);
	return true;
}

// FR-5: every screen lists the same scores in the same order.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoreLinesTest, "MultiplayerBase.Score.LinesInJoiningOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FScoreLinesTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Lines = FScoreRules::Lines({{257, 4, true}, {256, 2, false}});
	if (!TestEqual(TEXT("one line each"), Lines.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("first joiner"), Lines[0], FString(TEXT("Player 1: 2")));
	TestEqual(TEXT("the viewer is marked"), Lines[1], FString(TEXT("Player 2: 4 (you)")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
