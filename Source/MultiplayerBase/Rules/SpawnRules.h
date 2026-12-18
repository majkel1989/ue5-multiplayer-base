#pragma once

#include "CoreMinimal.h"

/** Where players and pickups appear. Plain C++ so that it can be tested without a world (D-7). */
struct FSpawnRules
{
	/**
	 * Picks the spot whose nearest occupied location is farthest away; the first one wins a tie.
	 * Returns INDEX_NONE when there are no spots.
	 */
	static int32 ChooseFarthest(TConstArrayView<FVector> Spots, TConstArrayView<FVector> Occupied);

	/**
	 * The same choice among the spots that none of Taken lies on, kept away from Avoid.
	 * Returns INDEX_NONE when every spot is taken.
	 */
	static int32 ChooseFree(
		TConstArrayView<FVector> Spots, TConstArrayView<FVector> Taken, TConstArrayView<FVector> Avoid);
};
