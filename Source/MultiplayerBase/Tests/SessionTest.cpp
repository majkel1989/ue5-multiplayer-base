#include "Misc/AutomationTest.h"

// Who may come and go, with a real host and joined clients in one editor process.
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "Components/PIENetworkComponent.h"
#include "Engine/NetConnection.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseGameState.h"
#include "Rules/ScoreRules.h"

NETWORK_TEST_CLASS(Session, "MultiplayerBase")
{
	FPIENetworkComponent<> Network{TestRunner, TestCommandBuilder, bInitializing};

	BEFORE_EACH()
	{
		FNetworkComponentBuilder<>()
			.WithClients(1)
			.AsListenServer()
			.WithGameMode(AMultiplayerBaseGameMode::StaticClass())
			.Build(Network);
	}

	static int32 Players(const FBasePIENetworkComponentState& Host)
	{
		return Host.World->GetAuthGameMode()->GetNumPlayers();
	}

	/** What the host answers someone who asks to come in; empty lets them. */
	static FString Ask(const FBasePIENetworkComponentState& Host, const TCHAR* Options = TEXT(""))
	{
		return Host.World->GetAuthGameMode()->GameSession->ApproveLogin(Options);
	}

	/** A player the host removes is told the connection is gone, which the engine logs as an error. */
	void ExpectOneRemoved()
	{
		TestRunner->AddExpectedError(TEXT("FailureType = ConnectionLost"), EAutomationExpectedErrorFlags::Contains, 1);
	}

	// FR-3.a, FR-3.b: with four in, a fifth is refused and the four stay; a freed place can be taken again.
	TEST_METHOD(FourPlayersFillTheGame)
	{
		ExpectOneRemoved();
		Network.ThenClientJoins()
			.ThenClientJoins()
			.UntilServer(TEXT("Four are in"), [](FBasePIENetworkComponentState& Host)
				{ return Players(Host) == 4; })
			.ThenServer(TEXT("A fifth is refused"),
				[this](FBasePIENetworkComponentState& Host)
				{
					ASSERT_THAT(AreEqual(FString(TEXT("Server full.")), Ask(Host)));
					ASSERT_THAT(IsFalse(Ask(Host, TEXT("?SpectatorOnly=1")).IsEmpty()));
					ASSERT_THAT(AreEqual(4, Players(Host)));
					Host.ClientConnections[2]->PlayerController->Destroy();
				})
			.UntilServer(TEXT("One has left"), [](FBasePIENetworkComponentState& Host)
				{ return Players(Host) == 3; })
			.ThenServer(TEXT("The place is free again"),
				[this](FBasePIENetworkComponentState& Host)
				{ ASSERT_THAT(IsTrue(Ask(Host).IsEmpty())); });
	}

	// FR-10.a: a client moves at the host's speed, not its own, so that its prediction agrees with the host.
	TEST_METHOD(ClientRunsAtTheHostsSpeed)
	{
		Network
			.ThenServer(TEXT("The host is set to another speed"),
				[](FBasePIENetworkComponentState& Host)
				{ Host.World->GetAuthGameMode<AMultiplayerBaseGameMode>()->Settings.RunningSpeed = 11.0f; })
			.ThenClientJoins()
			.UntilClient(TEXT("The joiner's own character has that speed"), 1,
				[](FBasePIENetworkComponentState& Client)
				{
					const APlayerController* Own = Client.World->GetFirstPlayerController();
					const ACharacter* Character = Own ? Own->GetCharacter() : nullptr;
					return Character && Character->GetCharacterMovement()->MaxWalkSpeed == 1100.0f;
				});
	}

	// FR-9.b: a player who joins mid-round starts at zero in that round. FR-9.a: when they leave, the others see it.
	TEST_METHOD(LateJoinerStartsAtZeroAndIsShownAsLeft)
	{
		ExpectOneRemoved();
		Network
			.UntilServer(TEXT("The round is being played"),
				[](FBasePIENetworkComponentState& Host)
				{
					const AMultiplayerBaseGameState* State = Host.World->GetGameState<AMultiplayerBaseGameState>();
					return State && State->Phase == ERoundPhase::Playing;
				})
			.ThenServer(TEXT("The host has points already"),
				[](FBasePIENetworkComponentState& Host)
				{
					APlayerState* Player = Host.World->GetFirstPlayerController()->PlayerState;
					Player->SetScore(3.0f);
					Player->ForceNetUpdate();
				})
			.ThenClientJoins()
			.UntilClient(TEXT("The late joiner is in the same round at zero"), 1,
				[](FBasePIENetworkComponentState& Client)
				{
					const AMultiplayerBaseGameState* State = Client.World->GetGameState<AMultiplayerBaseGameState>();
					const APlayerController* Own = Client.World->GetFirstPlayerController();
					if (!State || !Own || !Own->PlayerState || State->Phase != ERoundPhase::Playing ||
						State->SecondsLeft <= 0)
					{
						return false;
					}
					const TArray<FString> Lines = FScoreRules::Lines(State->ScoreEntries(Own->PlayerState));
					return Lines.Num() == 3 && Lines[0] == TEXT("Player 1: 3") && Lines[2] == TEXT("Player 3: 0 (you)");
				})
			.ThenServer(TEXT("The late joiner leaves"),
				[](FBasePIENetworkComponentState& Host)
				{ Host.ClientConnections[1]->PlayerController->Destroy(); })
			.UntilClient(TEXT("The first client is shown who left"), 0,
				[](FBasePIENetworkComponentState& Client)
				{
					const AMultiplayerBaseGameState* State = Client.World->GetGameState<AMultiplayerBaseGameState>();
					if (!State || State->PlayerArray.Num() != 2)
					{
						return false;
					}
					const TArray<FString> Lines = FScoreRules::Lines(State->ScoreEntries());
					return Lines.Num() == 3 && Lines[2] == TEXT("Player 3: 0 (left)");
				});
	}
};

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
