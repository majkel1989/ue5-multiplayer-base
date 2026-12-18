#include "MultiplayerBaseGameState.h"

#include "Net/UnrealNetwork.h"

void AMultiplayerBaseGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMultiplayerBaseGameState, Phase);
	DOREPLIFETIME(AMultiplayerBaseGameState, SecondsLeft);
}
