#include "MultiplayerBaseGameState.h"

#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

TArray<FScoreRules::FEntry> AMultiplayerBaseGameState::ScoreEntries(const APlayerState* Viewer) const
{
	TArray<FScoreRules::FEntry> Entries;
	for (const APlayerState* Player : PlayerArray)
	{
		// Who has just left can still be in the engine's list for a moment.
		if (Player && !Departed.ContainsByPredicate([Player](const FDepartedPlayer& Gone)
						  { return Gone.PlayerId == Player->GetPlayerId(); }))
		{
			Entries.Add({Player->GetPlayerId(), FMath::RoundToInt32(Player->GetScore()), Player == Viewer});
		}
	}
	for (const FDepartedPlayer& Gone : Departed)
	{
		Entries.Add({Gone.PlayerId, Gone.Score, false, true});
	}
	return Entries;
}

void AMultiplayerBaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMultiplayerBaseGameState, Phase);
	DOREPLIFETIME(AMultiplayerBaseGameState, SecondsLeft);
	DOREPLIFETIME(AMultiplayerBaseGameState, WinnerIds);
	DOREPLIFETIME(AMultiplayerBaseGameState, Departed);
}
