#pragma once

#include "CoreMinimal.h"

/** Where players and pickups appear. Plain C++ so that it can be tested without a world (D-7). */
struct FSpawnRules
{
	/** A spot above this height is on a platform: only the jump boost gets a player there (FR-12.b). */
	static constexpr double HighSpotZ = 150.0;
	static bool IsHigh(const FVector& Spot) { return Spot.Z > HighSpotZ; }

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

	/**
	 * Where a pickup goes. One that may lie high fills a free high spot that nobody is at; otherwise, and for
	 * every other pickup, it is a free spot on the floor. Returns INDEX_NONE when there is none.
	 */
	static int32 ChoosePickupSpot(TConstArrayView<FVector> Spots, TConstArrayView<FVector> Taken,
		TConstArrayView<FVector> Avoid, bool bMayBeHigh);
};
