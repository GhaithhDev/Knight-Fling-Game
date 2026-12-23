#include "Settings/FlingProgressSettings.h"

namespace
{
	FFlingUpgradeDefinition MakeUpgrade(FName Id, const TCHAR* Name, const TCHAR* Description, EFlingStat Stat,
		float ValuePerLevel, int32 MaxLevel, int32 BaseCost, float CostGrowth, const TCHAR* ValueFormat, float ValueDisplayScale)
	{
		FFlingUpgradeDefinition Upgrade;
		Upgrade.Id = Id;
		Upgrade.DisplayName = FText::FromString(Name);
		Upgrade.Description = FText::FromString(Description);
		Upgrade.Stat = Stat;
		Upgrade.ValuePerLevel = ValuePerLevel;
		Upgrade.MaxLevel = MaxLevel;
		Upgrade.BaseCost = BaseCost;
		Upgrade.CostGrowth = CostGrowth;
		Upgrade.ValueFormat = FText::FromString(ValueFormat);
		Upgrade.ValueDisplayScale = ValueDisplayScale;
		return Upgrade;
	}
}

UFlingProgressSettings::UFlingProgressSettings()
{
	BaseStats.Add(EFlingStat::LaunchSpeed, 2300.f);
	BaseStats.Add(EFlingStat::Bounciness, 0.42f);
	BaseStats.Add(EFlingStat::AbilityCharges, 1.f);
	BaseStats.Add(EFlingStat::CoinMultiplier, 1.f);

	Upgrades.Add(MakeUpgrade(TEXT("CatapultPower"), TEXT("Catapult Power"), TEXT("Fling harder."),
		EFlingStat::LaunchSpeed, 350.f, 10, 20, 1.45f, TEXT("{0} m/s"), 0.01f));
	Upgrades.Add(MakeUpgrade(TEXT("SpringArmor"), TEXT("Spring Armor"), TEXT("Bounce higher off the ground."),
		EFlingStat::Bounciness, 0.04f, 8, 30, 1.5f, TEXT("{0}% rebound"), 100.f));
	Upgrades.Add(MakeUpgrade(TEXT("KnightStamina"), TEXT("Knight Stamina"), TEXT("One more dash or slam per fling."),
		EFlingStat::AbilityCharges, 1.f, 4, 60, 2.f, TEXT("{0} uses"), 1.f));
	Upgrades.Add(MakeUpgrade(TEXT("GoldenGreed"), TEXT("Golden Greed"), TEXT("Coins you grab are worth more."),
		EFlingStat::CoinMultiplier, 0.25f, 8, 40, 1.55f, TEXT("{0} gold a coin"), 1.f));
}

const FFlingUpgradeDefinition* UFlingProgressSettings::FindUpgrade(FName Id) const
{
	return Upgrades.FindByPredicate([Id](const FFlingUpgradeDefinition& Upgrade) { return Upgrade.Id == Id; });
}

float UFlingProgressSettings::GetBaseStat(EFlingStat Stat) const
{
	const float* Value = BaseStats.Find(Stat);
	return Value ? *Value : 0.f;
}
