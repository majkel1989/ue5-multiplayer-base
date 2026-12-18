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
	};

	/** One line per player, numbered by joining order so that every screen reads the same. */
	static TArray<FString> Lines(TArray<FEntry> Entries);

	/** The players with the highest score among those given, so whoever has left cannot win (FR-8). */
	static TArray<int32> Winners(const TArray<FEntry>& Entries);

	/** Who won, numbered as in Lines. A winner who is no longer in Entries has left since the round ended. */
	static FString Result(const TArray<int32>& WinnerIds, TArray<FEntry> Entries);
};
