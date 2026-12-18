#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseHUD.h"
#include "MultiplayerBasePickup.h"
#include "Rules/ScoreRules.h"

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
	};
} // namespace

// FR-5: a started game has one pickup, and every player gets the screen that shows the scores.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupStartTest, "MultiplayerBase.Pickup.OneWhenPlayStarts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPickupStartTest::RunTest(const FString& Parameters)
{
	const FPlayingWorld Playing;
	AMultiplayerBaseGameMode* GameMode = Playing.World->SpawnActor<AMultiplayerBaseGameMode>();
	GameMode->StartPlay();

	int32 Pickups = 0;
	for (TActorIterator<AMultiplayerBasePickup> It(Playing.World); It; ++It)
	{
		++Pickups;
	}
	TestEqual(TEXT("pickups"), Pickups, 1);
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
