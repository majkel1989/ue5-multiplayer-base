#include "Rules/BoostRules.h"

void FBoostRules::Grant(EBoost Boost)
{
	if (Boost == EBoost::Speed)
	{
		SpeedLeft = Seconds;
	}
	else if (Boost == EBoost::Jump)
	{
		JumpLeft = Seconds;
	}
}

void FBoostRules::Advance(float DeltaSeconds)
{
	// One long frame must not use up the grace together with the boost.
	const auto Left = [DeltaSeconds](float Before)
	{
		return FMath::Max(Before - DeltaSeconds, Before > 0.0f ? 0.0f : -GraceSeconds);
	};
	SpeedLeft = Left(SpeedLeft);
	JumpLeft = Left(JumpLeft);
}

void FBoostRules::End()
{
	SpeedLeft = FMath::Min(SpeedLeft, 0.0f);
	JumpLeft = FMath::Min(JumpLeft, 0.0f);
}

uint8 FBoostRules::Active() const
{
	return LeftAbove(0.0f);
}

uint8 FBoostRules::Allowed() const
{
	return LeftAbove(-GraceSeconds);
}

EBoost FBoostRules::KindOfPickup(int32 Index)
{
	// The boosts come early, so that a match with only three pickups has both.
	switch (Index % 5)
	{
		case 1:
			return EBoost::Speed;
		case 2:
			return EBoost::Jump;
		default:
			return EBoost::None;
	}
}

uint8 FBoostRules::LeftAbove(float Limit) const
{
	return (SpeedLeft > Limit ? static_cast<uint8>(EBoost::Speed) : 0) |
		   (JumpLeft > Limit ? static_cast<uint8>(EBoost::Jump) : 0);
}
