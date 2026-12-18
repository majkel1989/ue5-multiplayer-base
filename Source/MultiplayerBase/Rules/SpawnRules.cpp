#include "Rules/SpawnRules.h"

int32 FSpawnRules::ChooseFarthest(TConstArrayView<FVector> Spots, TConstArrayView<FVector> Occupied)
{
	int32 Best = INDEX_NONE;
	double BestClearance = -1.0;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		double Clearance = TNumericLimits<double>::Max();
		for (const FVector& Location : Occupied)
		{
			Clearance = FMath::Min(Clearance, FVector::DistSquared(Spots[Index], Location));
		}

		if (Clearance > BestClearance)
		{
			Best = Index;
			BestClearance = Clearance;
		}
	}
	return Best;
}

int32 FSpawnRules::ChooseFree(
	TConstArrayView<FVector> Spots, TConstArrayView<FVector> Taken, TConstArrayView<FVector> Avoid)
{
	// Closer than this to a spot is lying on it.
	constexpr double SameSpot = 100.0;

	TArray<FVector> Free;
	TArray<int32> FreeIndices;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const bool bTaken = Taken.ContainsByPredicate(
			[&Spots, Index](const FVector& Location) { return FVector::Dist(Spots[Index], Location) < SameSpot; });
		if (!bTaken)
		{
			Free.Add(Spots[Index]);
			FreeIndices.Add(Index);
		}
	}

	const int32 Chosen = ChooseFarthest(Free, Avoid);
	return Chosen == INDEX_NONE ? INDEX_NONE : FreeIndices[Chosen];
}
