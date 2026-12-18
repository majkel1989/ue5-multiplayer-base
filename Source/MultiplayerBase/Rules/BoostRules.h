#pragma once

#include "CoreMinimal.h"

#include "BoostRules.generated.h"

/** What a pickup gives besides its points (FR-12). The values are bits, so that a set of boosts fits one byte. */
UENUM()
enum class EBoost : uint8
{
	None = 0,
	Speed = 1,
	Jump = 2
};

/**
 * One player's boosts and when they end. Plain C++ so that it can be tested without a world (D-7). The host
 * alone grants and ends them (D-5).
 */
struct FBoostRules
{
	static constexpr float Seconds = 8.0f;
	/** 7 m/s becomes 10.5 m/s. */
	static constexpr float SpeedFactor = 1.5f;
	/** Take-off speed; the jump gets about 2.25 times as high, from 0.9 m to 2 m. */
	static constexpr float JumpFactor = 1.5f;
	/** Moves a client made before it heard that its boost was over still count for this long. */
	static constexpr float GraceSeconds = 0.5f;

	/** Starts a boost, or starts its time again. The other kind is left as it is. */
	void Grant(EBoost Boost);
	void Advance(float DeltaSeconds);
	/** Ends every boost now. */
	void End();

	/** The boosts that are on, as EBoost bits. */
	uint8 Active() const;
	/** The boosts a client's move may still use: those that are on or have only just ended. */
	uint8 Allowed() const;

	/** The kind of the pickup placed as number Index: in every five, one gives speed and one a higher jump. */
	static EBoost KindOfPickup(int32 Index);

private:
	uint8 LeftAbove(float Limit) const;

	float SpeedLeft = -GraceSeconds;
	float JumpLeft = -GraceSeconds;
};
