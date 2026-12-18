#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Rules/RoundRules.h"
#include "Rules/ScoreRules.h"

#include "MultiplayerBaseGameState.generated.h"

/** What every player is told about the round. The host writes it; clients only read it (D-5). */
UCLASS()
class AMultiplayerBaseGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Everyone who is in and their score, with Viewer marked, as the score rules take them. */
	TArray<FScoreRules::FEntry> ScoreEntries(const APlayerState* Viewer = nullptr) const;

	/** The host's time: clients show it and never count on their own (FR-7). */
	UPROPERTY(Replicated)
	ERoundPhase Phase = ERoundPhase::Waiting;

	UPROPERTY(Replicated)
	int32 SecondsLeft = 0;

	/** Player ids of whoever won, more than one on a tie; empty outside the results (FR-8). */
	UPROPERTY(Replicated)
	TArray<int32> WinnerIds;
};
