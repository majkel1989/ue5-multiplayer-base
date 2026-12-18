#include "MultiplayerBaseGameState.h"

#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

TArray<FScoreRules::FEntry> AMultiplayerBaseGameState::ScoreEntries(const APlayerState* Viewer) const
{
	TArray<FScoreRules::FEntry> Entries;
	for (const APlayerState* Player : PlayerArray)
	{
		if (Player)
		{
			Entries.Add({Player->GetPlayerId(), FMath::RoundToInt32(Player->GetScore()), Player == Viewer});
		}
	}
	return Entries;
}

void AMultiplayerBaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMultiplayerBaseGameState, Phase);
	DOREPLIFETIME(AMultiplayerBaseGameState, SecondsLeft);
	DOREPLIFETIME(AMultiplayerBaseGameState, WinnerIds);
}
