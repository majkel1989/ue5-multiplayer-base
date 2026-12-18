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
};
