#include "Rules/ScoreRules.h"

namespace
{
	/** Joining order, which gives each player the same number on every screen. */
	void SortByJoining(TArray<FScoreRules::FEntry>& Entries)
	{
		Entries.Sort(
			[](const FScoreRules::FEntry& A, const FScoreRules::FEntry& B)
			{ return A.PlayerId < B.PlayerId; });
	}

	FString Name(int32 Index, const FScoreRules::FEntry& Entry)
	{
		return FString::Printf(TEXT("Player %d%s"), Index + 1, Entry.bIsViewer ? TEXT(" (you)") : TEXT(""));
	}
} // namespace

TArray<FString> FScoreRules::Lines(TArray<FEntry> Entries)
{
	SortByJoining(Entries);

	TArray<FString> Result;
	for (const FEntry& Entry : Entries)
	{
		const TCHAR* Mark = Entry.bLeft ? TEXT(" (left)") : Entry.bIsViewer ? TEXT(" (you)")
																			: TEXT("");
		Result.Add(FString::Printf(TEXT("Player %d: %d%s"), Result.Num() + 1, Entry.Score, Mark));
	}
	return Result;
}

TArray<int32> FScoreRules::Winners(const TArray<FEntry>& Entries)
{
	TArray<int32> Ids;
	int32 Best = MIN_int32;
	for (const FEntry& Entry : Entries)
	{
		if (Entry.bLeft)
		{
			continue;
		}
		if (Entry.Score > Best)
		{
			Best = Entry.Score;
			Ids.Reset();
		}
		if (Entry.Score == Best)
		{
			Ids.Add(Entry.PlayerId);
		}
	}
	Ids.Sort();
	return Ids;
}

FString FScoreRules::Result(const TArray<int32>& WinnerIds, TArray<FEntry> Entries)
{
	if (WinnerIds.IsEmpty())
	{
		return FString();
	}
	SortByJoining(Entries);

	TArray<FString> Names;
	TOptional<int32> Points;
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		if (!Entries[Index].bLeft && WinnerIds.Contains(Entries[Index].PlayerId))
		{
			Names.Add(Name(Index, Entries[Index]));
			Points = Entries[Index].Score;
		}
	}
	for (int32 Missing = WinnerIds.Num() - Names.Num(); Missing > 0; --Missing)
	{
		Names.Add(TEXT("a player who left"));
	}

	const FString Last = Names.Pop();
	FString Text = Names.IsEmpty() ? TEXT("Winner: ") + Last
								   : TEXT("Tie: ") + FString::Join(Names, TEXT(", ")) + TEXT(" and ") + Last;
	if (Points)
	{
		Text += FString::Printf(TEXT(", %d %s"), *Points, *Points == 1 ? TEXT("point") : TEXT("points"));
	}
	return Text;
}
