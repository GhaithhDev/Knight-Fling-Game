#include "Settings/FlingLaunchSettings.h"

#include "Settings/FlingColor.h"

namespace
{
	FLaunchGrade MakeGrade(FName Id, const TCHAR* Label, float Min, float Max, float Multiplier, const FLinearColor& Color, FName Feel)
	{
		FLaunchGrade Grade;
		Grade.Id = Id;
		Grade.Label = FText::FromString(Label);
		Grade.MinMeter = Min;
		Grade.MaxMeter = Max;
		Grade.SpeedMultiplier = Multiplier;
		Grade.Color = Color;
		Grade.FeelPreset = Feel;
		return Grade;
	}
}

UFlingLaunchSettings::UFlingLaunchSettings()
{
	// Best first. Overshooting the PERFECT band still lands in GREAT, so pressing late isn't a fail.
	Grades.Add(MakeGrade(TEXT("Perfect"), TEXT("PERFECT!"), 0.86f, 0.95f, 1.3f, FlingColor::Hex(TEXT("#B43F2D")), TEXT("LaunchPerfect")));
	Grades.Add(MakeGrade(TEXT("Great"), TEXT("GREAT!"), 0.7f, 1.f, 1.12f, FlingColor::Hex(TEXT("#C98A2B")), TEXT("LaunchGreat")));
	Grades.Add(MakeGrade(TEXT("Good"), TEXT("GOOD"), 0.45f, 1.f, 1.f, FlingColor::Hex(TEXT("#86512F")), TEXT("LaunchGood")));

	FallbackGrade = MakeGrade(TEXT("Weak"), TEXT("WEAK..."), 0.f, 1.f, 0.9f, FlingColor::Hex(TEXT("#695047")), TEXT("LaunchWeak"));
	FallbackGrade.bShowOnMeter = false;
}

const FLaunchGrade& UFlingLaunchSettings::EvaluateGrade(float Meter) const
{
	for (const FLaunchGrade& Grade : Grades)
	{
		if (Meter >= Grade.MinMeter && Meter <= Grade.MaxMeter)
		{
			return Grade;
		}
	}
	return FallbackGrade;
}
