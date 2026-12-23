#include "Progress/FlingProgressSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Progress/FlingSaveGame.h"
#include "Settings/FlingProgressSettings.h"

namespace
{
	constexpr int32 SaveUserIndex = 0;

	UFlingSaveGame* MakeFreshSave()
	{
		UFlingSaveGame* Save = Cast<UFlingSaveGame>(UGameplayStatics::CreateSaveGameObject(UFlingSaveGame::StaticClass()));
		Save->Coins = GetDefault<UFlingProgressSettings>()->StartingCoins;
		return Save;
	}
}

UFlingProgressSubsystem* UFlingProgressSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UFlingProgressSubsystem>() : nullptr;
}

void UFlingProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const FString& Slot = GetDefault<UFlingProgressSettings>()->SaveSlotName;
	if (UGameplayStatics::DoesSaveGameExist(Slot, SaveUserIndex))
	{
		SaveData = Cast<UFlingSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, SaveUserIndex));
	}
	if (!SaveData)
	{
		SaveData = MakeFreshSave();
	}
}

int32 UFlingProgressSubsystem::GetCoins() const
{
	return SaveData->Coins;
}

float UFlingProgressSubsystem::GetBestDistance() const
{
	return SaveData->BestDistanceMeters;
}

int32 UFlingProgressSubsystem::GetRunsCompleted() const
{
	return SaveData->RunsCompleted;
}

int32 UFlingProgressSubsystem::GetUpgradeLevel(FName UpgradeId) const
{
	const int32* Level = SaveData->UpgradeLevels.Find(UpgradeId);
	return Level ? *Level : 0;
}

int32 UFlingProgressSubsystem::GetUpgradeCost(FName UpgradeId) const
{
	const FFlingUpgradeDefinition* Upgrade = GetDefault<UFlingProgressSettings>()->FindUpgrade(UpgradeId);
	const int32 Level = GetUpgradeLevel(UpgradeId);
	if (!Upgrade || Level >= Upgrade->MaxLevel)
	{
		return INDEX_NONE;
	}
	return FMath::RoundToInt(Upgrade->BaseCost * FMath::Pow(Upgrade->CostGrowth, static_cast<float>(Level)));
}

bool UFlingProgressSubsystem::CanAfford(FName UpgradeId) const
{
	const int32 Cost = GetUpgradeCost(UpgradeId);
	return Cost != INDEX_NONE && SaveData->Coins >= Cost;
}

bool UFlingProgressSubsystem::TryBuyUpgrade(FName UpgradeId)
{
	if (!CanAfford(UpgradeId))
	{
		return false;
	}
	SaveData->Coins -= GetUpgradeCost(UpgradeId);
	SaveData->UpgradeLevels.FindOrAdd(UpgradeId) += 1;
	CommitChange();
	return true;
}

float UFlingProgressSubsystem::GetStat(EFlingStat Stat) const
{
	const UFlingProgressSettings* Settings = GetDefault<UFlingProgressSettings>();
	float Value = Settings->GetBaseStat(Stat);
	for (const FFlingUpgradeDefinition& Upgrade : Settings->Upgrades)
	{
		if (Upgrade.Stat == Stat)
		{
			Value += Upgrade.ValuePerLevel * GetUpgradeLevel(Upgrade.Id);
		}
	}
	return Value;
}

FFlingRunReward UFlingProgressSubsystem::CompleteRun(const FFlingRunStats& Stats, ERunEndReason Reason)
{
	const UFlingProgressSettings* Settings = GetDefault<UFlingProgressSettings>();

	FFlingRunReward Reward;
	Reward.Reason = Reason;
	Reward.DistanceCoins = FMath::FloorToInt(Stats.DistanceMeters * Settings->CoinsPerMeter);
	Reward.PickupCoins = FMath::RoundToInt(Stats.CoinsCollected * GetStat(EFlingStat::CoinMultiplier));
	Reward.BonusCoins = Reason == ERunEndReason::ReachedDemoEnd ? Settings->DemoEndBonusCoins : 0;
	Reward.TotalCoins = Reward.DistanceCoins + Reward.PickupCoins + Reward.BonusCoins;
	Reward.bNewBest = Stats.DistanceMeters > SaveData->BestDistanceMeters;

	SaveData->Coins += Reward.TotalCoins;
	SaveData->RunsCompleted += 1;
	SaveData->BestDistanceMeters = FMath::Max(SaveData->BestDistanceMeters, Stats.DistanceMeters);
	SaveData->bReachedDemoEnd |= Reason == ERunEndReason::ReachedDemoEnd;
	CommitChange();
	return Reward;
}

void UFlingProgressSubsystem::ResetProgress()
{
	SaveData = MakeFreshSave();
	CommitChange();
}

void UFlingProgressSubsystem::GrantCoins(int32 Amount)
{
	SaveData->Coins = FMath::Max(0, SaveData->Coins + Amount);
	CommitChange();
}

void UFlingProgressSubsystem::Save()
{
	UGameplayStatics::SaveGameToSlot(SaveData, GetDefault<UFlingProgressSettings>()->SaveSlotName, SaveUserIndex);
}

void UFlingProgressSubsystem::CommitChange()
{
	Save();
	OnProgressChanged.Broadcast();
}
