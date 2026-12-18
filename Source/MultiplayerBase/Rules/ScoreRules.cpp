#include "Rules/ScoreRules.h"

TArray<FString> FScoreRules::Lines(TArray<FEntry> Entries)
{
	Entries.Sort([](const FEntry& A, const FEntry& B) { return A.PlayerId < B.PlayerId; });

	TArray<FString> Result;
	for (const FEntry& Entry : Entries)
	{
		Result.Add(FString::Printf(TEXT("Player %d: %d%s"), Result.Num() + 1, Entry.Score,
			Entry.bIsViewer ? TEXT(" (you)") : TEXT("")));
	}
	return Result;
}
