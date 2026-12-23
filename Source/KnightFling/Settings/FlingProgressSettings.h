// Progress tunables: the save slot, the coin economy, each stat's base value, and the upgrades the shop
// sells. Adding an upgrade is adding a row here (and an EFlingStat if it raises something new).
// Project Settings > Knight Fling > Progress.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingProgressSettings.generated.h"

USTRUCT(BlueprintType)
struct FFlingUpgradeDefinition
{
	GENERATED_BODY()

	/** Save key. Never rename once players have saves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FText Description;

	/** The stat each level raises. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	EFlingStat Stat = EFlingStat::LaunchSpeed;

	/** Added to the stat per level (in the stat's unit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	float ValuePerLevel = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	int32 MaxLevel = 5;

	/** Price of the first level, in coins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	int32 BaseCost = 20;

	/** Each level costs this much more than the last (1.5 = 50% more). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	float CostGrowth = 1.5f;

	/** How the workshop writes the stat, e.g. "{0} m/s". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	FText ValueFormat;

	/** Multiplies the stat before showing it (0.01 turns cm/s into m/s, 100 a share into percent). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Upgrade")
	float ValueDisplayScale = 1.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Progress"))
class KNIGHTFLING_API UFlingProgressSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingProgressSettings();

	const FFlingUpgradeDefinition* FindUpgrade(FName Id) const;

	float GetBaseStat(EFlingStat Stat) const;

	UPROPERTY(Config, EditAnywhere, Category = "Save")
	FString SaveSlotName = TEXT("KnightFling");

	/** Coins a fresh save starts with. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	int32 StartingCoins = 0;

	/** Coins paid per metre travelled. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	float CoinsPerMeter = 0.35f;

	/** Bonus coins for reaching the demo's end. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	int32 DemoEndBonusCoins = 150;

	/** Feel preset played as the knight flies past the best distance so far (Project Settings > Feel). */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName BestPassedFeelPreset = TEXT("BestPassed");

	/** Each stat before upgrades (launch speed in cm/s, bounciness 0-1, charges, coin multiplier). */
	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	TMap<EFlingStat, float> BaseStats;

	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (TitleProperty = "DisplayName"))
	TArray<FFlingUpgradeDefinition> Upgrades;
};
