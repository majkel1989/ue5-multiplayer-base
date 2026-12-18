#include "Misc/AutomationTest.h"
#include "Rules/ScoreRules.h"

#if WITH_DEV_AUTOMATION_TESTS

// FR-8.a, FR-8.b: the highest score wins, and equal highest scores all win.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoreWinnersTest, "MultiplayerBase.Score.WinnersAndTies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FScoreWinnersTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("one winner"), FScoreRules::Winners({{1, 2}, {2, 5}, {3, 4}}) == TArray<int32>{2});
	TestTrue(TEXT("a tie, in joining order"), FScoreRules::Winners({{3, 4}, {2, 1}, {1, 4}}) == TArray<int32>{1, 3});
	TestTrue(TEXT("nobody scored: all tie"), FScoreRules::Winners({{1, 0}, {2, 0}}) == TArray<int32>{1, 2});
	TestTrue(TEXT("nobody there"), FScoreRules::Winners({}).IsEmpty());
	return true;
}

// FR-8.a, FR-8.b: every screen words the winner or the tie the same way, numbered as on the scoreboard.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoreResultTest, "MultiplayerBase.Score.ResultLine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FScoreResultTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("a winner"), FScoreRules::Result({257}, {{257, 5}, {256, 2, true}}),
		FString(TEXT("Winner: Player 2, 5 points")));
	TestEqual(TEXT("the viewer wins"), FScoreRules::Result({256}, {{256, 1, true}, {257, 0}}),
		FString(TEXT("Winner: Player 1 (you), 1 point")));
	TestEqual(TEXT("a tie of two"), FScoreRules::Result({256, 257}, {{256, 4}, {257, 4, true}, {258, 1}}),
		FString(TEXT("Tie: Player 1 and Player 2 (you), 4 points")));
	TestEqual(TEXT("a tie of three"), FScoreRules::Result({1, 2, 3}, {{1, 0}, {2, 0}, {3, 0}}),
		FString(TEXT("Tie: Player 1, Player 2 and Player 3, 0 points")));
	TestEqual(TEXT("nobody won"), FScoreRules::Result({}, {{1, 0}}), FString());
	return true;
}

// FR-8, watch out for: a winner who leaves while the results are shown is not mistaken for someone else.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoreDepartedTest, "MultiplayerBase.Score.WinnerWhoLeft",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FScoreDepartedTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("the winner is gone"), FScoreRules::Result({2}, {{1, 3}, {3, 1}}),
		FString(TEXT("Winner: a player who left")));
	TestEqual(TEXT("one of a tie is gone"), FScoreRules::Result({1, 2}, {{1, 3}, {3, 1}}),
		FString(TEXT("Tie: Player 1 and a player who left, 3 points")));
	return true;
}

// FR-9.a: a player who left stays listed as gone, keeps the others' numbers, and cannot win.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScoreLeftTest, "MultiplayerBase.Score.PlayerWhoLeft",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FScoreLeftTest::RunTest(const FString& Parameters)
{
	const TArray<FScoreRules::FEntry> Entries = {{3, 1}, {1, 2, true}, {2, 9, false, true}};
	const TArray<FString> Lines = FScoreRules::Lines(Entries);
	if (!TestEqual(TEXT("one line each"), Lines.Num(), 3))
	{
		return false;
	}
	TestEqual(TEXT("the leaver"), Lines[1], FString(TEXT("Player 2: 9 (left)")));
	TestEqual(TEXT("the next keeps the number"), Lines[2], FString(TEXT("Player 3: 1")));
	TestTrue(TEXT("the leaver cannot win"), FScoreRules::Winners(Entries) == TArray<int32>{1});
	TestEqual(TEXT("a winner who then left"), FScoreRules::Result({2}, Entries),
		FString(TEXT("Winner: a player who left")));
	TestEqual(TEXT("numbers count the leaver"), FScoreRules::Result({3}, Entries),
		FString(TEXT("Winner: Player 3, 1 point")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
