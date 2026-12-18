#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Rules/RoundRules.h"

#include "MultiplayerBaseGameState.generated.h"

/** What every player is told about the round. The host writes it; clients only read it (D-5). */
UCLASS()
class AMultiplayerBaseGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The host's time: clients show it and never count on their own (FR-7). */
	UPROPERTY(Replicated)
	ERoundPhase Phase = ERoundPhase::Waiting;

	UPROPERTY(Replicated)
	int32 SecondsLeft = 0;
};
