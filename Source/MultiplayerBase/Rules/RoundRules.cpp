#include "Rules/RoundRules.h"

bool FRoundRules::Advance(float DeltaSeconds, int32 Players)
{
	const bool bEnoughPlayers = Players >= MinPlayers;
	if (Phase == ERoundPhase::Waiting)
	{
		if (!bEnoughPlayers)
		{
			return false;
		}
	}
	else
	{
		SecondsLeft -= DeltaSeconds;
		if (SecondsLeft > 0.0f)
		{
			return false;
		}
	}

	// A round that is being played goes on to the end however many are left; only the next one needs two.
	if (Phase == ERoundPhase::Playing)
	{
		Phase = ERoundPhase::Results;
		SecondsLeft = ResultsSeconds;
	}
	else
	{
		Phase = bEnoughPlayers ? ERoundPhase::Playing : ERoundPhase::Waiting;
		SecondsLeft = bEnoughPlayers ? PlayingSeconds : 0.0f;
	}
	return true;
}

int32 FRoundRules::WholeSecondsLeft() const
{
	return FMath::CeilToInt32(SecondsLeft);
}

FString FRoundRules::Status(ERoundPhase Phase, int32 SecondsLeft)
{
	const FString Time = FString::Printf(TEXT("%d:%02d"), SecondsLeft / 60, SecondsLeft % 60);
	switch (Phase)
	{
		case ERoundPhase::Playing:
			return TEXT("Time left ") + Time;
		case ERoundPhase::Results:
			return TEXT("Round over, next in ") + Time;
		default:
			return TEXT("Waiting for players");
	}
}
