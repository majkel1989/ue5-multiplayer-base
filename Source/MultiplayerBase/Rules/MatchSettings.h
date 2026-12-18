#pragma once

#include "CoreMinimal.h"

/**
 * What the owner can change without compiling (FR-10). Only the host reads it. Plain C++ so that it can be
 * tested without a world (D-7).
 */
struct FMatchSettings
{
	/** How long the playing part of a round lasts; 10 to 3600. */
	int32 RoundSeconds = 180;
	/** Pickups on the map at once; 1 to 50, and always one fewer than the map has spots. */
	int32 PickupCount = 5;
	/** 1 to 100. */
	int32 PointsPerPickup = 1;
	/** The host and those who join; 2 to 4. */
	int32 PlayerLimit = 4;
	/** Metres per second; 2 to 20. */
	float RunningSpeed = 7.0f;

	/**
	 * Takes each value that Find gives for its name. A missing or unusable one keeps its default and adds a
	 * line to OutProblems.
	 */
	static FMatchSettings Read(TFunctionRef<bool(const TCHAR* Name, FString& OutValue)> Find,
		TArray<FString>& OutProblems);
};
