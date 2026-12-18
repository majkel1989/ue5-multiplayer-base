#pragma once

#include "CoreMinimal.h"

/** How scores are listed. Plain C++ so that it can be tested without a world (D-7). */
struct FScoreRules
{
	struct FEntry
	{
		int32 PlayerId = 0;
		int32 Score = 0;
		bool bIsViewer = false;
		/** Gone since the round started: still listed, never a winner (FR-9.a). */
		bool bLeft = false;
	};

	/** One line per player, numbered by joining order so that every screen reads the same. */
	static TArray<FString> Lines(TArray<FEntry> Entries);

	/** The players with the highest score among those still in: whoever has left cannot win (FR-8). */
	static TArray<int32> Winners(const TArray<FEntry>& Entries);

	/** Who won, numbered as in Lines. A winner who has left since the round ended is not named. */
	static FString Result(const TArray<int32>& WinnerIds, TArray<FEntry> Entries);
};
