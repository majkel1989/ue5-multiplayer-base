#pragma once

#include "CoreMinimal.h"

/** Where a player appears. Plain C++ so that it can be tested without a world (D-7). */
struct FSpawnRules
{
	/**
	 * Picks the start whose nearest player is farthest away; the first one wins a tie.
	 * Returns INDEX_NONE when there are no starts.
	 */
	static int32 ChooseStart(TConstArrayView<FVector> Starts, TConstArrayView<FVector> Players);
};
