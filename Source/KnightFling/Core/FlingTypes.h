// Shared game-wide types: the run's phases, the stats upgrades can raise, and what a run records and pays.
#pragma once

#include "CoreMinimal.h"

#include "FlingTypes.generated.h"

/** The run's phases, in the order the game mode moves through them. */
UENUM(BlueprintType)
enum class EFlingPhase : uint8
{
	None,
	/** The knight sits in the catapult and the player tilts the aim arrow. */
	Aiming,
	/** The power meter sweeps; the next press releases. */
	Charging,
	/** The arm is swinging; the knight leaves when it reaches the top. */
	Launching,
	/** The knight is in the air or sliding; abilities work. */
	Flying,
	/** The knight has stopped; a short beat before the results. */
	Landing,
	Results,
	Shop
};

/** A number that upgrades raise. Base values and upgrades live in Project Settings > Knight Fling > Progress. */
UENUM(BlueprintType)
enum class EFlingStat : uint8
{
	/** Launch speed at a full meter, in cm/s. */
	LaunchSpeed,
	/** How much speed a bounce keeps (physics restitution, 0 to 1). */
	Bounciness,
	/** Dash and slam uses per run. */
	AbilityCharges,
	/** Multiplies the coins picked up during a run. */
	CoinMultiplier
};

UENUM(BlueprintType)
enum class ERunEndReason : uint8
{
	Stopped,
	ReachedDemoEnd,
	/** The treasure where a side road stops. */
	ReachedRoadEnd
};

/** What happened during the current run. The game state owns it; the HUD and results read it. */
USTRUCT(BlueprintType)
struct FFlingRunStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	float DistanceMeters = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	float MaxHeightMeters = 0.f;

	/** Coins picked up or knocked loose, combo included, before the coin multiplier upgrade. */
	UPROPERTY(BlueprintReadOnly, Category = "Run")
	int32 CoinsCollected = 0;

	/** Guards and crates hit. */
	UPROPERTY(BlueprintReadOnly, Category = "Run")
	int32 Bonks = 0;

	/** Most hits in one combo. */
	UPROPERTY(BlueprintReadOnly, Category = "Run")
	int32 BestCombo = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	FName LaunchGrade;

	/** The road this run's route ends on. Each has its own best distance and treasure. None = the main road. */
	UPROPERTY(BlueprintReadOnly, Category = "Run")
	FName RoadId;

	/** Junctions reached for the first time. */
	UPROPERTY(BlueprintReadOnly, Category = "Run")
	TArray<FName> FoundJunctions;
};

/** The coins a finished run paid out. The progress subsystem computes it. */
USTRUCT(BlueprintType)
struct FFlingRunReward
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 DistanceCoins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 PickupCoins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 BonusCoins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	int32 TotalCoins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	bool bNewBest = false;

	UPROPERTY(BlueprintReadOnly, Category = "Reward")
	ERunEndReason Reason = ERunEndReason::Stopped;
};
