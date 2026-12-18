#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/AutomationTest.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameMode.h"
#include "Rules/SpawnRules.h"

#if WITH_DEV_AUTOMATION_TESTS

// FR-4, T-2: players never spawn on the same spot.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpawnChoiceTest, "MultiplayerBase.Spawn.ChoosesStartFarthestFromPlayers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpawnChoiceTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Starts = {
		FVector(0, 0, 0), FVector(100, 0, 0), FVector(1000, 0, 0), FVector(500, 0, 0)};

	TestEqual(TEXT("no starts"), FSpawnRules::ChooseFarthest({}, {}), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("nobody in yet"), FSpawnRules::ChooseFarthest(Starts, {}), 0);
	TestEqual(TEXT("one player at the first start"), FSpawnRules::ChooseFarthest(Starts, {Starts[0]}), 2);
	TestEqual(TEXT("players at both ends"), FSpawnRules::ChooseFarthest(Starts, {Starts[0], Starts[2]}), 3);
	TestEqual(TEXT("one start left"), FSpawnRules::ChooseFarthest(Starts, {Starts[0], Starts[2], Starts[3]}), 1);
	return true;
}

// FR-5.a: a pickup goes to a spot no other pickup is on, as far from the players as such a spot can be.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpawnFreeSpotTest, "MultiplayerBase.Spawn.ChoosesAFreeSpot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpawnFreeSpotTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Spots = {
		FVector(0, 0, 0), FVector(500, 0, 0), FVector(1000, 0, 0), FVector(2000, 0, 0)};

	TestEqual(TEXT("nothing taken"), FSpawnRules::ChooseFree(Spots, {}, {}), 0);
	TestEqual(TEXT("the farthest free spot"), FSpawnRules::ChooseFree(Spots, {Spots[3]}, {Spots[0]}), 2);
	TestEqual(TEXT("a taken spot is never chosen"),
		FSpawnRules::ChooseFree(Spots, {Spots[0], Spots[2], Spots[3]}, {Spots[1]}), 1);
	TestEqual(TEXT("all taken"), FSpawnRules::ChooseFree(Spots, Spots, {}), static_cast<int32>(INDEX_NONE));
	return true;
}

// FR-12.b: only a pickup that may lie high goes to a high spot, and it takes a free one first.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpawnHighSpotTest, "MultiplayerBase.Spawn.HighSpotsAreForSomePickups",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpawnHighSpotTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Spots = {FVector(0, 0, 80), FVector(1000, 0, 80), FVector(500, 500, 230)};
	const int32 None = INDEX_NONE;

	TestEqual(TEXT("the high spot first"), FSpawnRules::ChoosePickupSpot(Spots, {}, {}, true), 2);
	TestEqual(TEXT("others stay on the floor"), FSpawnRules::ChoosePickupSpot(Spots, {}, {}, false), 0);
	TestEqual(TEXT("the floor when the high spot is taken"),
		FSpawnRules::ChoosePickupSpot(Spots, {Spots[2]}, {Spots[0]}, true), 1);
	TestEqual(TEXT("not onto a player standing up there"),
		FSpawnRules::ChoosePickupSpot(Spots, {}, {FVector(500, 500, 240)}, true), 0);
	TestEqual(TEXT("never high, even with the floor full"),
		FSpawnRules::ChoosePickupSpot(Spots, {Spots[0], Spots[1]}, {}, false), None);
	return true;
}

// FR-4, T-2: the game mode uses the rule, so four joining players get four different starts.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpawnWorldTest, "MultiplayerBase.Spawn.FourPlayersGetFourStarts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpawnWorldTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

	for (const FVector& Location : {FVector(1200, 1200, 100), FVector(-1200, 1200, 100),
			 FVector(-1200, -1200, 100), FVector(1200, -1200, 100)})
	{
		World->SpawnActor<APlayerStart>(Location, FRotator::ZeroRotator);
	}

	AMultiplayerBaseGameMode* GameMode = World->SpawnActor<AMultiplayerBaseGameMode>();
	TSet<const AActor*> Used;
	for (int32 Player = 0; Player < 4; ++Player)
	{
		const AActor* Start = GameMode->FindPlayerStart(nullptr);
		if (!TestNotNull(TEXT("a start is found"), Start))
		{
			break;
		}
		Used.Add(Start);
		World->SpawnActor<AMultiplayerBaseCharacter>(Start->GetActorLocation(), Start->GetActorRotation());
	}
	TestEqual(TEXT("different starts used"), Used.Num(), 4);

	// Several free starts crowd one player and one is far away. The engine's own choice is random
	// among free starts, so only the project's rule always answers with the far one.
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->IsA<APlayerStart>() || It->IsA<APawn>())
		{
			It->Destroy();
		}
	}
	for (const double X : {200.0, 400.0, 600.0, 800.0, 1000.0, 1200.0, 1400.0})
	{
		World->SpawnActor<APlayerStart>(FVector(X, 0, 100), FRotator::ZeroRotator);
	}
	const AActor* Far = World->SpawnActor<APlayerStart>(FVector(5000, 0, 100), FRotator::ZeroRotator);
	World->SpawnActor<AMultiplayerBaseCharacter>(FVector(0, 0, 100), FRotator::ZeroRotator);
	TestTrue(TEXT("the far start is chosen"), GameMode->FindPlayerStart(nullptr) == Far);

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
