#include "Misc/AutomationTest.h"
#include "Rules/BoostRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr uint8 SpeedBit = static_cast<uint8>(EBoost::Speed);
	constexpr uint8 JumpBit = static_cast<uint8>(EBoost::Jump);
} // namespace

// FR-12.a: a boost ends by itself, each kind on its own time.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoostTimingTest, "MultiplayerBase.Boost.EndsByItself",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBoostTimingTest::RunTest(const FString& Parameters)
{
	FBoostRules Boosts;
	TestEqual(TEXT("none at first"), Boosts.Active(), 0);
	TestEqual(TEXT("none allowed at first"), Boosts.Allowed(), 0);

	Boosts.Grant(EBoost::None);
	TestEqual(TEXT("a plain pickup gives none"), Boosts.Active(), 0);

	Boosts.Grant(EBoost::Speed);
	TestEqual(TEXT("speed only"), Boosts.Active(), SpeedBit);
	Boosts.Advance(FBoostRules::Seconds - 1.0f);
	Boosts.Grant(EBoost::Jump);
	TestEqual(TEXT("both at once"), Boosts.Active(), SpeedBit | JumpBit);
	Boosts.Advance(1.0f);
	TestEqual(TEXT("speed is over, jump goes on"), Boosts.Active(), JumpBit);
	Boosts.Grant(EBoost::Jump);
	Boosts.Advance(FBoostRules::Seconds - 0.5f);
	TestEqual(TEXT("taking it again starts its time again"), Boosts.Active(), JumpBit);
	Boosts.Advance(0.5f);
	TestEqual(TEXT("all over"), Boosts.Active(), 0);
	return true;
}

// FR-12.c: what a client's moves may use follows what the host granted, with a short grace at the end.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoostGraceTest, "MultiplayerBase.Boost.GraceIsShort",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBoostGraceTest::RunTest(const FString& Parameters)
{
	FBoostRules Boosts;
	Boosts.Grant(EBoost::Speed);
	TestEqual(TEXT("only what was granted"), Boosts.Allowed(), SpeedBit);

	Boosts.End();
	TestEqual(TEXT("ended"), Boosts.Active(), 0);
	TestEqual(TEXT("moves on their way still count"), Boosts.Allowed(), SpeedBit);
	Boosts.Advance(FBoostRules::GraceSeconds / 2.0f);
	Boosts.End();
	Boosts.Advance(FBoostRules::GraceSeconds / 2.0f);
	TestEqual(TEXT("then no more, and ending twice adds nothing"), Boosts.Allowed(), 0);

	Boosts.Grant(EBoost::Jump);
	Boosts.Advance(FBoostRules::Seconds + 10.0f);
	TestEqual(TEXT("over after one long frame"), Boosts.Active(), 0);
	TestEqual(TEXT("which leaves the grace"), Boosts.Allowed(), JumpBit);
	return true;
}

// FR-12.a: some pickups give a boost, also when a match has few of them.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBoostKindsTest, "MultiplayerBase.Boost.SomePickupsGiveOne",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBoostKindsTest::RunTest(const FString& Parameters)
{
	const auto Count = [](int32 Pickups, EBoost Kind)
	{
		int32 Found = 0;
		for (int32 Index = 0; Index < Pickups; ++Index)
		{
			Found += FBoostRules::KindOfPickup(Index) == Kind ? 1 : 0;
		}
		return Found;
	};
	TestEqual(TEXT("one of three is plain"), Count(3, EBoost::None), 1);
	TestEqual(TEXT("one of three gives speed"), Count(3, EBoost::Speed), 1);
	TestEqual(TEXT("one of three gives a jump"), Count(3, EBoost::Jump), 1);
	TestEqual(TEXT("three of five are plain"), Count(5, EBoost::None), 3);
	TestEqual(TEXT("two of ten give speed"), Count(10, EBoost::Speed), 2);
	TestEqual(TEXT("two of ten give a jump"), Count(10, EBoost::Jump), 2);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

// A boosted client on a slow connection, with a real host, in one editor process.
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/BoxComponent.h"
#include "Components/PIENetworkComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/NetConnection.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseMovement.h"
#include "MultiplayerBasePickup.h"

NETWORK_TEST_CLASS(BoostNetwork, "MultiplayerBase")
{
	static constexpr float RunSpeed = 700.0f;
	static constexpr float FloorTop = 5000.0f;

	FPIENetworkComponent<> Network{TestRunner, TestCommandBuilder, bInitializing};
	FPacketSimulationSettings Lag;

	/** The joined player's character as the host has it, read while the client is being driven. */
	TWeakObjectPtr<AMultiplayerBaseCharacter> OnHost;
	int32 Corrections = 0;
	float LastCorrectedAt = 0.0f;
	int32 Frames = 0;
	float FastestOnHost = 0.0f;
	double Highest = 0.0;

	BEFORE_EACH()
	{
		// Each way, in milliseconds: more than any local network has.
		Lag.PktLag = 50;
		FNetworkComponentBuilder<>()
			.WithClients(1)
			.AsListenServer()
			.WithGameMode(AMultiplayerBaseGameMode::StaticClass())
			.WithPacketSimulationSettings(&Lag)
			.Build(Network);
	}

	/** A wide floor far above the pickups; the test map has none. */
	static void AddFloor(UWorld * World)
	{
		AActor* Floor = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Floor, TEXT("Floor"));
		Box->InitBoxExtent(FVector(50000, 50000, 50));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetMobility(EComponentMobility::Static);
		Box->SetRelativeLocation(FVector(0, 0, FloorTop - 50.0f));
		Floor->SetRootComponent(Box);
		Box->RegisterComponent();
	}

	static AMultiplayerBaseCharacter* Own(const FBasePIENetworkComponentState& Client)
	{
		const APlayerController* Controller = Client.World->GetFirstPlayerController();
		return Controller ? Cast<AMultiplayerBaseCharacter>(Controller->GetPawn()) : nullptr;
	}

	/** One frame of running ahead, noting whether the host disagreed with where the client is. */
	AMultiplayerBaseCharacter* Run(FBasePIENetworkComponentState & Client)
	{
		AMultiplayerBaseCharacter* Character = Own(Client);
		Character->AddMovementInput(FVector::ForwardVector);
		Highest = FMath::Max(Highest, Character->GetActorLocation().Z);
		const UMultiplayerBaseMovement* Movement = OnHost->GetBoostMovement();
		// The engine notes the time whenever the host finds the client in the wrong place, and only then.
		const float CorrectedAt = Movement->GetPredictionData_Server_Character()->LastUpdateTime;
		Corrections += CorrectedAt != LastCorrectedAt ? 1 : 0;
		LastCorrectedAt = CorrectedAt;
		FastestOnHost = FMath::Max(FastestOnHost, static_cast<float>(Movement->Velocity.Size2D()));
		++Frames;
		return Character;
	}

	/** Both on the floor, the client running at its normal speed and the host agreeing with it. */
	void StartRunning()
	{
		Network
			.UntilServer(TEXT("The host has the joined player"),
				[this](FBasePIENetworkComponentState& Host)
				{
					const UNetConnection* Connection = Host.ClientConnections[0];
					const APlayerController* Controller = Connection ? Connection->PlayerController.Get() : nullptr;
					OnHost = Controller ? Cast<AMultiplayerBaseCharacter>(Controller->GetPawn()) : nullptr;
					return OnHost.IsValid();
				})
			.UntilClients(TEXT("The client has it too"),
				[](FBasePIENetworkComponentState& Client)
				{ return Own(Client) != nullptr; })
			.ThenClients(TEXT("A floor for the client"),
				[](FBasePIENetworkComponentState& Client)
				{ AddFloor(Client.World); })
			.ThenServer(TEXT("A floor for the host, and the player on it"),
				[this](FBasePIENetworkComponentState& Host)
				{
					AddFloor(Host.World);
					OnHost->SetActorLocation(FVector(-40000, 0, FloorTop + 100.0f), false, nullptr, ETeleportType::TeleportPhysics);
				})
			.UntilClients(TEXT("The client runs and the host agrees"),
				[this](FBasePIENetworkComponentState& Client)
				{
					const int32 Before = Corrections;
					const AMultiplayerBaseCharacter* Character = Run(Client);
					const UMultiplayerBaseMovement* Movement = Character->GetBoostMovement();
					if (Corrections != Before || !Movement->IsMovingOnGround() ||
						Character->GetActorLocation().Z < FloorTop || Movement->Velocity.Size2D() < RunSpeed - 1.0f)
					{
						Frames = 0;
					}
					return Frames >= 60;
				})
			.Then(TEXT("Count from here"),
				[this]()
				{
					Corrections = 0;
					Frames = 0;
					FastestOnHost = 0.0f;
					Highest = 0.0;
				});
	}

	// FR-12.a: through the start of a boost, a boosted jump and its end, the host never has to pull the player back.
	TEST_METHOD(BoostedPlayerIsNotPulledBack)
	{
		StartRunning();
		Network
			.ThenServer(TEXT("The host grants both boosts"),
				[this](FBasePIENetworkComponentState&)
				{
					OnHost->GrantBoost(EBoost::Speed);
					OnHost->GrantBoost(EBoost::Jump);
				})
			.UntilClients(TEXT("The client runs faster"),
				[this](FBasePIENetworkComponentState& Client)
				{
					return Run(Client)->GetBoostMovement()->Velocity.Size2D() >
						   RunSpeed * FBoostRules::SpeedFactor - 1.0f;
				})
			.ThenClients(TEXT("It jumps"),
				[this](FBasePIENetworkComponentState& Client)
				{
					Highest = 0.0;
					Run(Client)->Jump();
				})
			.UntilClients(TEXT("It is in the air"),
				[this](FBasePIENetworkComponentState& Client)
				{ return Run(Client)->GetBoostMovement()->IsFalling(); })
			.UntilClients(TEXT("It lands"),
				[this](FBasePIENetworkComponentState& Client)
				{
					AMultiplayerBaseCharacter* Character = Run(Client);
					Character->StopJumping();
					return Character->GetBoostMovement()->IsMovingOnGround();
				})
			.ThenServer(TEXT("It jumped higher than without a boost; the boosts run out"),
				[this](FBasePIENetworkComponentState&)
				{
					const double JumpHeight = Highest - OnHost->GetActorLocation().Z;
					ASSERT_THAT(IsTrue(JumpHeight > 150.0));
					ASSERT_THAT(IsTrue(FastestOnHost > RunSpeed * FBoostRules::SpeedFactor - 5.0f));
					OnHost->AdvanceBoosts(FBoostRules::Seconds);
					Frames = 0;
				})
			.UntilClients(TEXT("The client is back at its normal speed and stays there"),
				[this](FBasePIENetworkComponentState& Client)
				{
					if (Run(Client)->GetBoostMovement()->Velocity.Size2D() > RunSpeed + 1.0f)
					{
						Frames = 0;
					}
					return Frames >= 60;
				})
			.ThenServer(TEXT("The host never disagreed"),
				[this](FBasePIENetworkComponentState&)
				{ ASSERT_THAT(AreEqual(0, Corrections)); });
	}

	// FR-12.d: a joined player sees which kind each pickup is, by its shape.
	TEST_METHOD(ClientSeesEachKind)
	{
		Network.UntilClients(TEXT("The client has a pickup of each shape, as the host placed them"),
			[](FBasePIENetworkComponentState& Client)
			{
				TMap<EBoost, int32> Kinds;
				TSet<const UStaticMesh*> Shapes;
				for (TActorIterator<AMultiplayerBasePickup> It(Client.World); It; ++It)
				{
					++Kinds.FindOrAdd(It->GetBoost());
					Shapes.Add(It->FindComponentByClass<UStaticMeshComponent>()->GetStaticMesh());
				}
				return Kinds.FindRef(EBoost::None) == 3 && Kinds.FindRef(EBoost::Speed) == 1 &&
					   Kinds.FindRef(EBoost::Jump) == 1 && Shapes.Num() == 3;
			});
	}

	// FR-12.c: a client that gives itself a boost runs no faster on the host, which pulls it back.
	TEST_METHOD(OnlyTheHostGivesBoosts)
	{
		StartRunning();
		Network
			.UntilClients(TEXT("The client says it is boosted"),
				[this](FBasePIENetworkComponentState& Client)
				{
					Run(Client)->GetBoostMovement()->UseBoosts(static_cast<uint8>(EBoost::Speed));
					return Frames >= 120;
				})
			.ThenServer(TEXT("The host did not go along"),
				[this](FBasePIENetworkComponentState&)
				{
					ASSERT_THAT(IsTrue(FastestOnHost < RunSpeed + 1.0f));
					ASSERT_THAT(IsTrue(Corrections > 0));
				});
	}
};

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
