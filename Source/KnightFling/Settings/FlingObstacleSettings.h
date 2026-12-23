// Obstacle tunables. Every kind of obstacle in the game is one row in Obstacles: its model, how it changes
// the knight's speed, what it pays, how it reacts and the feel it plays. Adding a new obstacle is adding a
// row here and placing Fling Obstacle actors with its Id in the map.
// Project Settings > Knight Fling > Obstacles.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingObstacleSettings.generated.h"

/** What the obstacle itself does when the knight hits it. */
UENUM(BlueprintType)
enum class EObstacleReaction : uint8
{
	/** Stays as it is (spikes). */
	None,
	/** Flies off spinning, then disappears (guards). */
	KnockAway,
	/** Breaks into debris (crates). */
	Shatter,
	/** Pops and shrinks away (coins). */
	Collect,
	/** Squashes and springs back; can be hit again (haystacks). */
	Squash
};

/** How a hit changes the knight. Applied in this order: forward, then vertical. */
USTRUCT(BlueprintType)
struct FObstacleImpact
{
	GENERATED_BODY()

	/** Multiplies forward speed (0.9 = loses 10%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float ForwardSpeedScale = 1.f;

	/** Adds forward speed, in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float ForwardSpeedAdd = 0.f;

	/** Multiplies vertical speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float VerticalSpeedScale = 1.f;

	/** Lifts the knight to at least this upward speed, in cm/s. 0 = no lift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float MinUpSpeed = 0.f;

	/** Coins the hit pays (before the coin multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	int32 Coins = 0;

	/** Ability charges the hit gives back, up to the knight's full set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	int32 Charges = 0;

	/** Dashing or slamming into it is a smash: no speed lost, a small boost and the charge back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bSmashable = false;

	/** Adds one to the combo (Project Settings > Combo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bBuildsCombo = false;

	/** Counts toward "guards bonked" on the results. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bCountsAsBonk = false;

	/** Ends the run (the demo's last obstacle, the treasure at the end of a side road). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	bool bEndsRun = false;

	/** What the run then counts as: decides the bonus and what the results say. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact", meta = (EditCondition = "bEndsRun"))
	ERunEndReason EndReason = ERunEndReason::ReachedDemoEnd;

	/** The knight ends up at least this far in front of it, in cm, however fast he came in, so a treasure is never
	 *  behind him. 0 = he stays where he hit it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float StopInFrontCm = 0.f;

	/** Squash on the knight (0.3 = 30% shorter for a moment). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact")
	float KnightSquash = 0.f;
};

USTRUCT(BlueprintType)
struct FObstacleDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	FName Id;

	/** Model name (a mesh called SM_<Model>, see Project Settings > Visuals). None = invisible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	FName Model;

	/** Model it changes to when knocked away (a guard's surprised pose). None keeps the first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	FName HitModel;

	/** Radius of the hit area, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float TriggerRadius = 60.f;

	/** Half the width of the hit area across the lane, in cm, when it is wider than the radius (barricades). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float TriggerHalfWidth = 0.f;

	/** Centre of the hit area from the obstacle's origin, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	FVector TriggerOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	EObstacleReaction Reaction = EObstacleReaction::None;

	/** Seconds before it can be hit again. 0 = only once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float RetriggerSeconds = 0.f;

	/** Idle spin while waiting, in degrees per second (coins). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float IdleSpinDegreesPerSecond = 0.f;

	/** Hops this high while waiting, in cm, and hops per second (nervous guards, floating pickups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float IdleHopCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	float IdleHopHz = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Obstacle")
	FObstacleImpact Impact;

	/** Feel preset played on hit (Project Settings > Feel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback")
	FName FeelPreset;

	/** Debris burst style played on hit (Project Settings > Feel). None = no burst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback")
	FName BurstStyle;

	/** Where the burst and the feel moment come from, in cm from the obstacle's origin. Zero = the middle of the hit area. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback")
	FVector BurstOffset = FVector::ZeroVector;

	/** Multiplies the burst pieces' own colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback")
	FLinearColor BurstColor = FLinearColor::White;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Obstacles"))
class KNIGHTFLING_API UFlingObstacleSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingObstacleSettings();

	const FObstacleDefinition* FindObstacle(FName Id) const;

	/** Every row's Id, for the picker on obstacles placed in the map. */
	UFUNCTION()
	static TArray<FName> GetObstacleIds();

	UPROPERTY(Config, EditAnywhere, Category = "Obstacles", meta = (TitleProperty = "Id"))
	TArray<FObstacleDefinition> Obstacles;

	/** Share of the knight's forward speed a knocked guard flies off with. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwayForwardScale = 0.75f;

	/** Upward speed a knocked guard flies off with, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwayUpSpeed = 1100.f;

	/** Sideways speed (left or right at random) a knocked guard flies off with, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwaySideSpeed = 750.f;

	/** Spin of a knocked guard, in degrees per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwaySpinDegrees = 420.f;

	/** Gravity on a knocked guard, in cm/s². */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwayGravity = 2000.f;

	/** Seconds before a knocked guard disappears. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Knock Away")
	float KnockAwayLifetime = 1.6f;

	/** Scale a collected coin pops to before shrinking. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Collect")
	float CollectPopScale = 1.6f;

	/** Seconds to pop up. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Collect")
	float CollectPopSeconds = 0.07f;

	/** Seconds to shrink away after the pop. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Collect")
	float CollectShrinkSeconds = 0.16f;

	/** How far a squashed haystack flattens (0.45 = 45% shorter). */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Squash")
	float SquashAmount = 0.45f;

	/** Squash spring speed, in wobbles per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Squash")
	float SquashSpringHz = 3.f;

	/** Squash spring damping (0 = wobbles forever, 1 = no overshoot). */
	UPROPERTY(Config, EditAnywhere, Category = "Reactions|Squash")
	float SquashSpringDamping = 0.3f;
};
