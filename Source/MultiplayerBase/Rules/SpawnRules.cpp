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
