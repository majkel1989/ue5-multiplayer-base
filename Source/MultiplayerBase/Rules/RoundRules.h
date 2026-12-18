#pragma once

#include "CoreMinimal.h"

#include "RoundRules.generated.h"

/** Which part of a round the game is in (FR-6). */
UENUM()
enum class ERoundPhase : uint8
{
	Waiting,
	Playing,
	Results
};

/**
 * When a round starts and ends. Plain C++ so that it can be tested without a world (D-7). The host alone
 * advances it (D-5).
 */
struct FRoundRules
{
	static constexpr int32 MinPlayers = 2;
	static constexpr float PlayingSeconds = 180.0f;
	static constexpr float ResultsSeconds = 10.0f;

	/** How long the next round is played; the host may set another (FR-10). */
	float PlayingLength = PlayingSeconds;

	ERoundPhase Phase = ERoundPhase::Waiting;
	/** Time left in the current phase; nothing while waiting. */
	float SecondsLeft = 0.0f;

	/** Moves the round on by the time that passed. True when the phase changed. */
	bool Advance(float DeltaSeconds, int32 Players);

	/** The time left as screens show it: a second counts until it is over. */
	int32 WholeSecondsLeft() const;

	/** The one line a screen shows about the round. */
	static FString Status(ERoundPhase Phase, int32 SecondsLeft);
};
