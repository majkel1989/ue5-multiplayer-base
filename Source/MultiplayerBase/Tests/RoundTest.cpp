#include "Misc/AutomationTest.h"
#include "Rules/RoundRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FRoundRules PlayingRound()
	{
		FRoundRules Round;
		Round.Advance(0.0f, FRoundRules::MinPlayers);
		return Round;
	}

	FRoundRules ResultsRound()
	{
		FRoundRules Round = PlayingRound();
		Round.Advance(FRoundRules::PlayingSeconds, FRoundRules::MinPlayers);
		return Round;
	}
} // namespace

// FR-6.a: the game waits until at least two players are in, then plays a timed round.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundStartTest, "MultiplayerBase.Round.WaitsForTwoPlayers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundStartTest::RunTest(const FString& Parameters)
{
	FRoundRules Round;
	TestFalse(TEXT("one player: no change"), Round.Advance(1000.0f, 1));
	TestTrue(TEXT("still waiting"), Round.Phase == ERoundPhase::Waiting);

	TestTrue(TEXT("two players: a change"), Round.Advance(0.1f, 2));
	TestTrue(TEXT("playing"), Round.Phase == ERoundPhase::Playing);
	TestEqual(TEXT("the whole round is left"), Round.SecondsLeft, FRoundRules::PlayingSeconds);
	return true;
}

// FR-6.a: the round is timed and then shows the results. It goes on when players leave (FR-6, watch out for).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundEndTest, "MultiplayerBase.Round.PlayingEndsInResults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundEndTest::RunTest(const FString& Parameters)
{
	FRoundRules Round = PlayingRound();
	TestFalse(TEXT("before the end: no change"), Round.Advance(FRoundRules::PlayingSeconds - 0.5f, 1));
	TestTrue(TEXT("still playing with one player"), Round.Phase == ERoundPhase::Playing);
	TestEqual(TEXT("the last second still counts"), Round.WholeSecondsLeft(), 1);

	TestTrue(TEXT("time is up"), Round.Advance(0.5f, 2));
	TestTrue(TEXT("results"), Round.Phase == ERoundPhase::Results);
	TestEqual(TEXT("results last a while"), Round.SecondsLeft, FRoundRules::ResultsSeconds);
	return true;
}

// FR-6.a: after the results a new round starts, or the game waits again if too few players are left.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundAgainTest, "MultiplayerBase.Round.ResultsLeadToTheNextRound",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundAgainTest::RunTest(const FString& Parameters)
{
	FRoundRules Again = ResultsRound();
	TestFalse(TEXT("results are still up"), Again.Advance(FRoundRules::ResultsSeconds - 1.0f, 2));
	TestTrue(TEXT("then a change"), Again.Advance(1.0f, 2));
	TestTrue(TEXT("a new round"), Again.Phase == ERoundPhase::Playing);
	TestEqual(TEXT("with its whole time"), Again.SecondsLeft, FRoundRules::PlayingSeconds);

	FRoundRules Alone = ResultsRound();
	TestTrue(TEXT("a change with one player"), Alone.Advance(FRoundRules::ResultsSeconds, 1));
	TestTrue(TEXT("waiting again"), Alone.Phase == ERoundPhase::Waiting);
	TestEqual(TEXT("no time shown"), Alone.WholeSecondsLeft(), 0);
	return true;
}

// FR-6.b: every screen words the part of the round the same way.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoundStatusTest, "MultiplayerBase.Round.StatusLine",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRoundStatusTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("waiting"), FRoundRules::Status(ERoundPhase::Waiting, 0), FString(TEXT("Waiting for players")));
	TestEqual(TEXT("playing"), FRoundRules::Status(ERoundPhase::Playing, 125), FString(TEXT("Time left 2:05")));
	TestEqual(TEXT("results"), FRoundRules::Status(ERoundPhase::Results, 7),
		FString(TEXT("Round over, next in 0:07")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
