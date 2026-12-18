#include "Rules/MatchSettings.h"

namespace
{
	/** Reads one number into Out when it is there, is a number and lies in the range. */
	void ReadNumber(TFunctionRef<bool(const TCHAR* Name, FString& OutValue)> Find, const TCHAR* Name, bool bWhole,
		double Min, double Max, double& Out, TArray<FString>& OutProblems)
	{
		FString Text;
		if (!Find(Name, Text) || Text.TrimStartAndEnd().IsEmpty())
		{
			OutProblems.Add(FString::Printf(TEXT("Match setting %s is missing; using %g"), Name, Out));
			return;
		}
		Text.TrimStartAndEndInline();
		const double Value = FCString::Atod(*Text);
		if (!Text.IsNumeric() || (bWhole && Text.Contains(TEXT("."))) || Value < Min || Value > Max)
		{
			OutProblems.Add(FString::Printf(TEXT("Match setting %s=%s is not a %s from %g to %g; using %g"), Name,
				*Text, bWhole ? TEXT("whole number") : TEXT("number"), Min, Max, Out));
			return;
		}
		Out = Value;
	}
} // namespace

FMatchSettings FMatchSettings::Read(
	TFunctionRef<bool(const TCHAR* Name, FString& OutValue)> Find, TArray<FString>& OutProblems)
{
	FMatchSettings Settings;
	const auto Whole = [&Find, &OutProblems](const TCHAR* Name, int32 Min, int32 Max, int32& Out)
	{
		double Value = Out;
		ReadNumber(Find, Name, true, Min, Max, Value, OutProblems);
		Out = static_cast<int32>(Value);
	};
	Whole(TEXT("RoundSeconds"), 10, 3600, Settings.RoundSeconds);
	Whole(TEXT("PickupCount"), 1, 50, Settings.PickupCount);
	Whole(TEXT("PointsPerPickup"), 1, 100, Settings.PointsPerPickup);
	Whole(TEXT("PlayerLimit"), 2, 4, Settings.PlayerLimit);

	double Speed = Settings.RunningSpeed;
	ReadNumber(Find, TEXT("RunningSpeed"), false, 2.0, 20.0, Speed, OutProblems);
	Settings.RunningSpeed = static_cast<float>(Speed);
	return Settings;
}
