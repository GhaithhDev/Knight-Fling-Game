#include "Settings/FlingComboSettings.h"

namespace
{
	FComboMilestone Milestone(int32 Count, const TCHAR* Label, FName FeelPreset)
	{
		FComboMilestone Result;
		Result.Count = Count;
		Result.Label = FText::FromString(Label);
		Result.FeelPreset = FeelPreset;
		return Result;
	}
}

UFlingComboSettings::UFlingComboSettings()
{
	Milestones = {
		Milestone(3, TEXT("Nice!"), TEXT("ComboUp")),
		Milestone(6, TEXT("Gallant!"), TEXT("ComboUp")),
		Milestone(9, TEXT("Heroic!"), TEXT("ComboUp")),
		Milestone(12, TEXT("Legendary!"), TEXT("ComboPeak")),
		Milestone(18, TEXT("For the king!"), TEXT("ComboPeak")),
	};
}

const FComboMilestone* UFlingComboSettings::FindMilestone(int32 Count) const
{
	return Milestones.FindByPredicate([Count](const FComboMilestone& Row) { return Row.Count == Count; });
}

int32 UFlingComboSettings::GetMultiplier(int32 Count) const
{
	return FMath::Clamp(1 + Count / FMath::Max(HitsPerMultiplier, 1), 1, MaxMultiplier);
}
