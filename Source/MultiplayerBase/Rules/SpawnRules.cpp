#include "Rules/SpawnRules.h"

int32 FSpawnRules::ChooseStart(TConstArrayView<FVector> Starts, TConstArrayView<FVector> Players)
{
	int32 Best = INDEX_NONE;
	double BestClearance = -1.0;
	for (int32 Index = 0; Index < Starts.Num(); ++Index)
	{
		double Clearance = TNumericLimits<double>::Max();
		for (const FVector& Player : Players)
		{
			Clearance = FMath::Min(Clearance, FVector::DistSquared(Starts[Index], Player));
		}

		if (Clearance > BestClearance)
		{
			Best = Index;
			BestClearance = Clearance;
		}
	}
	return Best;
}
