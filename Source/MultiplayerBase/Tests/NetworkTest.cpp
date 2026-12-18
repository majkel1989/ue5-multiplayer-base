#include "Misc/AutomationTest.h"

// A host and a joined client in one editor process, on the engine's network test helper.
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/PIENetworkComponent.h"
#include "Engine/NetConnection.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseGameState.h"
#include "MultiplayerBasePickup.h"

NETWORK_TEST_CLASS(Network, "MultiplayerBase")
{
	/** The joined player and the pickup, as one of the two games has them. */
	struct FView : public FBasePIENetworkComponentState
	{
		APawn* Pawn = nullptr;
		APlayerState* Player = nullptr;
		AMultiplayerBasePickup* Pickup = nullptr;

		bool Find(const APlayerController* Controller)
		{
			Pawn = Controller ? Controller->GetPawn() : nullptr;
			Player = Controller ? Controller->PlayerState.Get() : nullptr;
			const TActorIterator<AMultiplayerBasePickup> It(World);
			Pickup = It ? *It : nullptr;
			return Pawn && Player && Pickup;
		}
	};

	/** Scores are whole points held in a float. */
	static int32 Points(const APlayerState* Player)
	{
		return FMath::RoundToInt32(Player->GetScore());
	}

	/** How long a point the client gave itself gets to reach the host, if anything carried it. */
	static constexpr int32 FramesToWait = 30;

	FPIENetworkComponent<FView> Session{TestRunner, TestCommandBuilder, bInitializing};
	int32 JoinedBefore = 0;
	int32 HostBefore = 0;
	FVector PickupBefore = FVector::ZeroVector;
	int32 Frames = 0;

	BEFORE_EACH()
	{
		FNetworkComponentBuilder<FView>()
			.WithClients(1)
			.AsListenServer()
			.WithGameMode(AMultiplayerBaseGameMode::StaticClass())
			.Build(Session);
	}

	// FR-5.c: a client cannot change its own score; only the host's game awards points, and its point reaches
	// the client.
	TEST_METHOD(OnlyTheHostGivesPoints)
	{
		Session
			.UntilServer(TEXT("The host has the joined player"),
				[](FView& Host) {
					const UNetConnection* Connection = Host.ClientConnections[0];
					return Host.Find(Connection ? Connection->PlayerController.Get() : nullptr);
				})
			// FR-6.a, FR-6.b: with both players in, the round starts and the client is in the same part of it.
			.UntilServer(TEXT("The round is being played"),
				[](FView& Host) {
					const AMultiplayerBaseGameState* State = Host.World->GetGameState<AMultiplayerBaseGameState>();
					return State && State->Phase == ERoundPhase::Playing;
				})
			.UntilClients(TEXT("The client is told the round is being played, with the time left"),
				[](FView& Client) {
					const AMultiplayerBaseGameState* State = Client.World->GetGameState<AMultiplayerBaseGameState>();
					return State && State->Phase == ERoundPhase::Playing && State->SecondsLeft > 0;
				})
			.ThenServer(TEXT("The host notes the scores"),
				[this](FView& Host) {
					// Away from the pickup first, so that the host's touch further down is a new one.
					Host.Pawn->SetActorLocation(Host.Pickup->GetActorLocation() + FVector(0, 0, 5000));
					JoinedBefore = Points(Host.Player);
					HostBefore = Points(Host.World->GetFirstPlayerController()->PlayerState);
					PickupBefore = Host.Pickup->GetActorLocation();
				})
			.UntilClients(TEXT("The client shows the host's score"),
				[this](FView& Client) {
					return Client.Find(Client.World->GetFirstPlayerController()) &&
						   Points(Client.Player) == JoinedBefore;
				})
			.ThenClients(TEXT("The client touches its copy of the pickup and writes itself a score"),
				[this](FView& Client) {
					ASSERT_THAT(IsFalse(Client.Pickup->HasAuthority()));
					// Away first here too: a character already on the pickup would not touch it anew.
					Client.Pawn->SetActorLocation(Client.Pickup->GetActorLocation() + FVector(0, 0, 5000));
					ASSERT_THAT(IsFalse(Client.Pickup->IsOverlappingActor(Client.Pawn)));
					const int32 Shown = Points(Client.Player);
					Client.Pawn->SetActorLocation(Client.Pickup->GetActorLocation());
					ASSERT_THAT(IsTrue(Client.Pickup->IsOverlappingActor(Client.Pawn)));
					ASSERT_THAT(AreEqual(Shown, Points(Client.Player)));

					Client.Player->SetScore(JoinedBefore + 50);
				})
			.UntilServer(TEXT("Time passes"), [this](FView&) { return ++Frames >= FramesToWait; })
			.ThenServer(TEXT("The host saw none of it, then gives a point itself"),
				[this](FView& Host) {
					ASSERT_THAT(AreEqual(JoinedBefore, Points(Host.Player)));
					ASSERT_THAT(IsTrue(Host.Pickup->GetActorLocation().Equals(PickupBefore)));

					Host.Pawn->SetActorLocation(Host.Pickup->GetActorLocation());
					ASSERT_THAT(AreEqual(JoinedBefore + 1, Points(Host.Player)));
					ASSERT_THAT(AreEqual(HostBefore, Points(Host.World->GetFirstPlayerController()->PlayerState)));
				})
			.UntilClients(TEXT("The host's point replaces what the client wrote"),
				[this](FView& Client) { return Points(Client.Player) == JoinedBefore + 1; })
			// FR-7.b, FR-8.a: when play ends, the client is told who won, with the score the host holds.
			.ThenServer(TEXT("The host ends the round"),
				[](FView& Host) {
					Host.World->GetAuthGameMode<AMultiplayerBaseGameMode>()->AdvanceRound(
						FRoundRules::PlayingSeconds, FRoundRules::MinPlayers);
				})
			.UntilClients(TEXT("The client is told it won"),
				[this](FView& Client) {
					const AMultiplayerBaseGameState* State = Client.World->GetGameState<AMultiplayerBaseGameState>();
					return State && State->Phase == ERoundPhase::Results &&
						   State->WinnerIds == TArray<int32>{Client.Player->GetPlayerId()} &&
						   Points(Client.Player) == JoinedBefore + 1;
				});
	}
};

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
