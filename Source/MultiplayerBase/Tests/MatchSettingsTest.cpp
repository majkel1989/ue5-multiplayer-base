#include "Misc/AutomationTest.h"
#include "Rules/MatchSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FMatchSettings ReadFrom(const TMap<FString, FString>& Values, TArray<FString>& OutProblems)
	{
		return FMatchSettings::Read(
			[&Values](const TCHAR* Name, FString& OutValue)
			{
				const FString* Found = Values.Find(Name);
				OutValue = Found ? *Found : FString();
				return Found != nullptr;
			},
			OutProblems);
	}
} // namespace

// FR-10.a: every setting is taken from the file.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchValuesTest, "MultiplayerBase.Match.ReadsEveryValue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMatchValuesTest::RunTest(const FString& Parameters)
{
	TArray<FString> Problems;
	const FMatchSettings Settings = ReadFrom({{TEXT("RoundSeconds"), TEXT("60")}, {TEXT("PickupCount"), TEXT("3")},
												 {TEXT("PointsPerPickup"), TEXT("2")}, {TEXT("PlayerLimit"), TEXT("2")},
												 {TEXT("RunningSpeed"), TEXT("8.5")}},
		Problems);

	TestEqual(TEXT("round length"), Settings.RoundSeconds, 60);
	TestEqual(TEXT("pickups"), Settings.PickupCount, 3);
	TestEqual(TEXT("points"), Settings.PointsPerPickup, 2);
	TestEqual(TEXT("player limit"), Settings.PlayerLimit, 2);
	TestEqual(TEXT("running speed"), Settings.RunningSpeed, 8.5f);
	TestEqual(TEXT("no problems"), Problems.Num(), 0);
	return true;
}

// FR-10.b: a missing or out-of-range value falls back to its default, with a line that names it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchFallbackTest, "MultiplayerBase.Match.BadValuesFallBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMatchFallbackTest::RunTest(const FString& Parameters)
{
	TArray<FString> Problems;
	const FMatchSettings Missing = ReadFrom({}, Problems);
	TestEqual(TEXT("round length"), Missing.RoundSeconds, 180);
	TestEqual(TEXT("pickups"), Missing.PickupCount, 5);
	TestEqual(TEXT("points"), Missing.PointsPerPickup, 1);
	TestEqual(TEXT("player limit"), Missing.PlayerLimit, 4);
	TestEqual(TEXT("running speed"), Missing.RunningSpeed, 7.0f);
	TestEqual(TEXT("a line for each missing value"), Problems.Num(), 5);

	// Below the range, not a number, a fraction of a count, above the range, and too large for the type.
	Problems.Reset();
	const FMatchSettings Bad = ReadFrom({{TEXT("RoundSeconds"), TEXT("9")}, {TEXT("PickupCount"), TEXT("many")},
											{TEXT("PointsPerPickup"), TEXT("1.5")}, {TEXT("PlayerLimit"), TEXT("5")},
											{TEXT("RunningSpeed"), TEXT("99999999999999999999")}},
		Problems);
	TestEqual(TEXT("round length"), Bad.RoundSeconds, 180);
	TestEqual(TEXT("pickups"), Bad.PickupCount, 5);
	TestEqual(TEXT("points"), Bad.PointsPerPickup, 1);
	TestEqual(TEXT("player limit"), Bad.PlayerLimit, 4);
	TestEqual(TEXT("running speed"), Bad.RunningSpeed, 7.0f);
	if (TestEqual(TEXT("a line for each bad value"), Problems.Num(), 5))
	{
		TestTrue(TEXT("the line names the setting"), Problems[0].Contains(TEXT("RoundSeconds")));
	}

	// The ends of a range are inside it.
	Problems.Reset();
	const FMatchSettings Edges = ReadFrom(
		{{TEXT("RoundSeconds"), TEXT("10")}, {TEXT("RunningSpeed"), TEXT("20")}}, Problems);
	TestEqual(TEXT("shortest round"), Edges.RoundSeconds, 10);
	TestEqual(TEXT("fastest run"), Edges.RunningSpeed, 20.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
