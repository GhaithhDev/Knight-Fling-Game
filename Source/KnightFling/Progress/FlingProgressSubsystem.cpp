#include "Progress/FlingProgressSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Progress/FlingSaveGame.h"
#include "Settings/FlingProgressSettings.h"
#include "Settings/FlingRoadSettings.h"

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

float UFlingProgressSubsystem::GetBestDistance(FName RoadId) const
{
	return RoadId.IsNone() ? SaveData->BestDistanceMeters : SaveData->SideRoadBests.FindRef(RoadId);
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

bool UFlingProgressSubsystem::IsJunctionUnlocked(FName JunctionId) const
{
	return SaveData->UnlockedJunctions.Contains(JunctionId);
}

bool UFlingProgressSubsystem::HasUnlockedJunction() const
{
	return !SaveData->UnlockedJunctions.IsEmpty();
}

const TMap<FName, FName>& UFlingProgressSubsystem::GetRoadPicks() const
{
	return SaveData->RoadPicks;
}

FName UFlingProgressSubsystem::GetPickedRoad(FName JunctionId) const
{
	return SaveData->RoadPicks.FindRef(JunctionId);
}

int32 UFlingProgressSubsystem::GetPickCost(FName JunctionId, FName RoadId) const
{
	const bool bFree = RoadId.IsNone() || RoadId == GetPickedRoad(JunctionId) || !SaveData->RoadPicks.Contains(JunctionId);
	return bFree ? 0 : GetDefault<UFlingRoadSettings>()->SwitchCost;
}

bool UFlingProgressSubsystem::TryPickRoad(FName JunctionId, FName RoadId)
{
	const int32 Cost = GetPickCost(JunctionId, RoadId);
	if (!IsJunctionUnlocked(JunctionId) || RoadId == GetPickedRoad(JunctionId) || SaveData->Coins < Cost)
	{
		return false;
	}
	SaveData->Coins -= Cost;
	SaveData->RoadPicks.Add(JunctionId, RoadId);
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
	Reward.BonusCoins = GetEndBonus(Stats.RoadId, Reason);
	Reward.TotalCoins = Reward.DistanceCoins + Reward.PickupCoins + Reward.BonusCoins;
	Reward.bNewBest = Stats.DistanceMeters > GetBestDistance(Stats.RoadId);

	SaveData->Coins += Reward.TotalCoins;
	SaveData->RunsCompleted += 1;
	float& Best = Stats.RoadId.IsNone() ? SaveData->BestDistanceMeters : SaveData->SideRoadBests.FindOrAdd(Stats.RoadId);
	Best = FMath::Max(Best, Stats.DistanceMeters);
	SaveData->UnlockedJunctions.Append(Stats.FoundJunctions);
	if (Reason == ERunEndReason::ReachedRoadEnd)
	{
		SaveData->FoundTreasures.Add(Stats.RoadId);
	}
	SaveData->bReachedDemoEnd |= Reason == ERunEndReason::ReachedDemoEnd;
	CommitChange();
	return Reward;
}

int32 UFlingProgressSubsystem::GetEndBonus(FName RoadId, ERunEndReason Reason) const
{
	const UFlingRoadSettings* Roads = GetDefault<UFlingRoadSettings>();
	switch (Reason)
	{
	case ERunEndReason::ReachedDemoEnd:
		return GetDefault<UFlingProgressSettings>()->DemoEndBonusCoins;
	case ERunEndReason::ReachedRoadEnd:
		return SaveData->FoundTreasures.Contains(RoadId) ? Roads->RepeatTreasureCoins : Roads->FirstTreasureCoins;
	default:
		return 0;
	}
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
