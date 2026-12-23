// The player's progress: coins, upgrade levels and best distance, loaded at startup and saved after
// every change. It is the only place that decides prices, stat values and run payouts, so the shop,
// game mode and UI all ask it rather than doing the maths themselves.
// Reads Project Settings > Knight Fling > Progress.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "FlingProgressSubsystem.generated.h"

class UFlingSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingProgressChanged);

UCLASS()
class KNIGHTFLING_API UFlingProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UFlingProgressSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetCoins() const;
	float GetBestDistance() const;
	int32 GetRunsCompleted() const;
	int32 GetUpgradeLevel(FName UpgradeId) const;

	/** Price of the next level, or INDEX_NONE when maxed or unknown. */
	int32 GetUpgradeCost(FName UpgradeId) const;

	bool CanAfford(FName UpgradeId) const;

	/** Spends the coins and raises the level. Returns false (and changes nothing) if it can't. */
	bool TryBuyUpgrade(FName UpgradeId);

	/** The stat's base value plus every upgrade that raises it. */
	float GetStat(EFlingStat Stat) const;

	/** Pays out a finished run, records the best distance and saves. */
	FFlingRunReward CompleteRun(const FFlingRunStats& Stats, ERunEndReason Reason);

	/** Wipes the save back to a fresh start (dev command FlingResetProgress). */
	void ResetProgress();

	/** Adds coins without a run (dev command FlingAddCoins). */
	void GrantCoins(int32 Amount);

	UPROPERTY(BlueprintAssignable, Category = "Progress")
	FOnFlingProgressChanged OnProgressChanged;

private:
	void Save();
	void CommitChange();

	UPROPERTY(Transient)
	TObjectPtr<UFlingSaveGame> SaveData;
};
