// Combo tunables: hits in quick succession build a combo that multiplies the gold picked up, with a shout
// and a feel preset at each milestone. Which obstacles build it is set on their rows (Builds Combo).
// Project Settings > Knight Fling > Combo.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingComboSettings.generated.h"

/** A shout when the combo reaches a count. */
USTRUCT(BlueprintType)
struct FComboMilestone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	int32 Count = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	FName FeelPreset;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combo"))
class KNIGHTFLING_API UFlingComboSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingComboSettings();

	/** The milestone reached exactly at Count, or null. */
	const FComboMilestone* FindMilestone(int32 Count) const;

	/** Gold multiplier at a combo count. */
	int32 GetMultiplier(int32 Count) const;

	/** Time to land the next hit before the combo is lost, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Combo")
	float WindowSeconds = 3.f;

	/** Each coin buys back this much of that time, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Combo")
	float CoinSeconds = 0.35f;

	/** Hits for each step of the gold multiplier (4 = x2 at 4 hits, x3 at 8). */
	UPROPERTY(Config, EditAnywhere, Category = "Combo")
	int32 HitsPerMultiplier = 4;

	UPROPERTY(Config, EditAnywhere, Category = "Combo")
	int32 MaxMultiplier = 4;

	/** The combo shows on screen from this count. */
	UPROPERTY(Config, EditAnywhere, Category = "Combo")
	int32 ShowFromCount = 2;

	UPROPERTY(Config, EditAnywhere, Category = "Combo", meta = (TitleProperty = "Label"))
	TArray<FComboMilestone> Milestones;
};
