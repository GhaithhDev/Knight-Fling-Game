#include "Settings/FlingObstacleSettings.h"

namespace
{
	FObstacleDefinition MakeCoinObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Coin");
		Def.Model = TEXT("Coin");
		// Generous, so skimming past a coin still picks it up.
		Def.TriggerRadius = 120.f;
		Def.Reaction = EObstacleReaction::Collect;
		Def.IdleSpinDegreesPerSecond = 160.f;
		Def.Impact.Coins = 1;
		Def.FeelPreset = TEXT("CoinPickup");
		Def.BurstStyle = TEXT("Sparkle");
		return Def;
	}

	FObstacleDefinition MakeGuardObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Guard");
		Def.Model = TEXT("Guard");
		Def.HitModel = TEXT("GuardHit");
		Def.IdleHopCm = 9.f;
		Def.IdleHopHz = 1.6f;
		Def.TriggerRadius = 95.f;
		Def.TriggerOffset = FVector(0.f, 0.f, 100.f);
		Def.Reaction = EObstacleReaction::KnockAway;
		Def.Impact.ForwardSpeedScale = 0.97f;
		Def.Impact.MinUpSpeed = 900.f;
		Def.Impact.Coins = 2;
		Def.Impact.bCountsAsBonk = true;
		Def.Impact.bSmashable = true;
		Def.Impact.bBuildsCombo = true;
		Def.Impact.KnightSquash = 0.25f;
		Def.FeelPreset = TEXT("GuardHit");
		Def.BurstStyle = TEXT("Sparkle");
		return Def;
	}

	FObstacleDefinition MakeCrateObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Crate");
		Def.Model = TEXT("Crate");
		Def.TriggerRadius = 70.f;
		Def.TriggerOffset = FVector(0.f, 0.f, 45.f);
		Def.Reaction = EObstacleReaction::Shatter;
		Def.Impact.ForwardSpeedScale = 0.97f;
		Def.Impact.MinUpSpeed = 650.f;
		Def.Impact.Coins = 3;
		Def.Impact.bCountsAsBonk = true;
		Def.Impact.bSmashable = true;
		Def.Impact.bBuildsCombo = true;
		Def.Impact.KnightSquash = 0.15f;
		Def.FeelPreset = TEXT("CrateHit");
		Def.BurstStyle = TEXT("Splinters");
		return Def;
	}

	FObstacleDefinition MakeHaystackObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Haystack");
		Def.Model = TEXT("HayBale");
		Def.TriggerRadius = 110.f;
		Def.TriggerOffset = FVector(0.f, 0.f, 60.f);
		Def.Reaction = EObstacleReaction::Squash;
		Def.RetriggerSeconds = 0.35f;
		Def.Impact.ForwardSpeedScale = 0.97f;
		Def.Impact.MinUpSpeed = 1750.f;
		Def.Impact.bBuildsCombo = true;
		Def.Impact.KnightSquash = 0.35f;
		Def.FeelPreset = TEXT("HaystackBounce");
		Def.BurstStyle = TEXT("Straw");
		return Def;
	}

	FObstacleDefinition MakeSpikesObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Spikes");
		Def.Model = TEXT("Spikes");
		Def.TriggerRadius = 75.f;
		Def.TriggerHalfWidth = 150.f;
		Def.TriggerOffset = FVector(0.f, 0.f, 35.f);
		Def.Reaction = EObstacleReaction::None;
		Def.Impact.ForwardSpeedScale = 0.5f;
		Def.Impact.VerticalSpeedScale = 0.3f;
		Def.Impact.KnightSquash = 0.4f;
		Def.FeelPreset = TEXT("SpikeHit");
		Def.BurstStyle = TEXT("Sparkle");
		return Def;
	}

	FObstacleDefinition MakeBarricadeObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Barricade");
		Def.Model = TEXT("Barricade");
		Def.TriggerRadius = 95.f;
		Def.TriggerHalfWidth = 165.f;
		Def.TriggerOffset = FVector(0.f, 0.f, 85.f);
		Def.Reaction = EObstacleReaction::Shatter;
		Def.Impact.ForwardSpeedScale = 0.85f;
		Def.Impact.MinUpSpeed = 550.f;
		Def.Impact.Coins = 4;
		Def.Impact.bCountsAsBonk = true;
		Def.Impact.bSmashable = true;
		Def.Impact.bBuildsCombo = true;
		Def.Impact.KnightSquash = 0.2f;
		Def.FeelPreset = TEXT("CrateHit");
		Def.BurstStyle = TEXT("Planks");
		return Def;
	}

	// Floats at the top of a bounce; catching it gives an ability back.
	FObstacleDefinition MakeShieldPickup()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("ShieldPickup");
		Def.Model = TEXT("ShieldPickup");
		Def.TriggerRadius = 125.f;
		Def.Reaction = EObstacleReaction::Collect;
		Def.IdleSpinDegreesPerSecond = 110.f;
		Def.IdleHopCm = 26.f;
		Def.IdleHopHz = 0.6f;
		Def.Impact.Charges = 1;
		Def.Impact.bBuildsCombo = true;
		Def.FeelPreset = TEXT("ShieldPickup");
		Def.BurstStyle = TEXT("Sparkle");
		return Def;
	}

	// Drags at anyone low enough to touch it; harmless from above.
	FObstacleDefinition MakeMudObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Mud");
		Def.Model = TEXT("MudPatch");
		Def.TriggerRadius = 60.f;
		Def.TriggerHalfWidth = 130.f;
		Def.Reaction = EObstacleReaction::None;
		Def.Impact.ForwardSpeedScale = 0.7f;
		Def.Impact.VerticalSpeedScale = 0.5f;
		Def.Impact.KnightSquash = 0.25f;
		Def.FeelPreset = TEXT("MudSplat");
		Def.BurstStyle = TEXT("Mud");
		return Def;
	}

	// The demo's finish line. It stands at the Dragon's Tower in the map.
	FObstacleDefinition MakeDragonTowerObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("DragonTower");
		// No model of its own: the castle is scenery in the map. The hit area's front is the gate.
		Def.TriggerRadius = 1400.f;
		Def.TriggerOffset = FVector(850.f, 0.f, 500.f);
		Def.Reaction = EObstacleReaction::None;
		Def.Impact.ForwardSpeedScale = 0.f;
		Def.Impact.VerticalSpeedScale = 0.f;
		Def.Impact.bEndsRun = true;
		Def.Impact.KnightSquash = 0.4f;
		Def.FeelPreset = TEXT("DemoEnd");
		Def.BurstStyle = TEXT("Splinters");
		return Def;
	}

	// The end of a side road. Reaching it from any height counts, so its hit area fills the whole courtyard gate.
	FObstacleDefinition MakeTreasureObstacle()
	{
		FObstacleDefinition Def;
		Def.Id = TEXT("Treasure");
		Def.Model = TEXT("TreasureChest");
		Def.TriggerRadius = 900.f;
		Def.TriggerOffset = FVector(450.f, 0.f, 500.f);
		Def.Reaction = EObstacleReaction::Squash;
		Def.Impact.ForwardSpeedScale = 0.f;
		Def.Impact.VerticalSpeedScale = 0.f;
		Def.Impact.bEndsRun = true;
		Def.Impact.EndReason = ERunEndReason::ReachedRoadEnd;
		Def.Impact.StopInFrontCm = 420.f;
		Def.Impact.KnightSquash = 0.4f;
		Def.FeelPreset = TEXT("Treasure");
		Def.BurstStyle = TEXT("Coins");
		Def.BurstOffset = FVector(-60.f, 0.f, 200.f);
		return Def;
	}
}

UFlingObstacleSettings::UFlingObstacleSettings()
{
	Obstacles = {
		MakeCoinObstacle(),
		MakeGuardObstacle(),
		MakeCrateObstacle(),
		MakeHaystackObstacle(),
		MakeSpikesObstacle(),
		MakeBarricadeObstacle(),
		MakeShieldPickup(),
		MakeMudObstacle(),
		MakeDragonTowerObstacle(),
		MakeTreasureObstacle(),
	};
}

const FObstacleDefinition* UFlingObstacleSettings::FindObstacle(FName Id) const
{
	return Obstacles.FindByPredicate([Id](const FObstacleDefinition& Def) { return Def.Id == Id; });
}

TArray<FName> UFlingObstacleSettings::GetObstacleIds()
{
	TArray<FName> Ids;
	for (const FObstacleDefinition& Def : GetDefault<UFlingObstacleSettings>()->Obstacles)
	{
		Ids.Add(Def.Id);
	}
	return Ids;
}
