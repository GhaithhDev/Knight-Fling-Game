// Launch tunables: aiming, the power meter and its grades, and the catapult arm's swing.
// Project Settings > Knight Fling > Launch.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingLaunchSettings.generated.h"

/** One band of the power meter. The meter reads 0 (empty) to 1 (full). */
USTRUCT(BlueprintType)
struct FLaunchGrade
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FName Id;

	/** Text that pops up when the player releases in this band. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FText Label;

	/** Lowest meter value (0 to 1) in this band. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	float MinMeter = 0.f;

	/** Highest meter value (0 to 1) in this band. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	float MaxMeter = 1.f;

	/** Multiplies the launch speed (1 = no bonus). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	float SpeedMultiplier = 1.f;

	/** Colour of the label and of this band on the meter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FLinearColor Color = FLinearColor::White;

	/** Feel preset played as the knight leaves the cup (Project Settings > Feel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FName FeelPreset;

	/** Shown as a band on the meter. The fallback grade is not. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	bool bShowOnMeter = true;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Launch"))
class KNIGHTFLING_API UFlingLaunchSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingLaunchSettings();

	/** The first grade whose band holds Meter, or the fallback grade. */
	const FLaunchGrade& EvaluateGrade(float Meter) const;

	/** Lowest aim angle, in degrees above the ground. */
	UPROPERTY(Config, EditAnywhere, Category = "Aim")
	float MinAimDegrees = 10.f;

	/** Highest aim angle, in degrees above the ground. */
	UPROPERTY(Config, EditAnywhere, Category = "Aim")
	float MaxAimDegrees = 55.f;

	/** Aim angle at the start of each run, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Aim")
	float StartAimDegrees = 30.f;

	/** How fast holding aim up or down tilts the arrow, in degrees per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Aim")
	float AimDegreesPerSecond = 45.f;

	/** Full meter sweeps (empty, full, empty) per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Meter")
	float MeterCyclesPerSecond = 0.8f;

	/** Launch speed at an empty meter, as a fraction of the full-meter speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Meter")
	float MinPowerFraction = 0.35f;

	/** Meter bands, best first; the first band holding the meter value wins. */
	UPROPERTY(Config, EditAnywhere, Category = "Meter")
	TArray<FLaunchGrade> Grades;

	/** Grade used when the meter is in no band. */
	UPROPERTY(Config, EditAnywhere, Category = "Meter")
	FLaunchGrade FallbackGrade;

	/** Feel preset played the instant the player releases, before the arm swings. */
	UPROPERTY(Config, EditAnywhere, Category = "Meter")
	FName ReleaseFeelPreset = TEXT("ChargeRelease");

	/** The ratchet clicks this many times as the meter fills, higher each time, and once per this many
	 *  degrees of aiming. Each click plays its feel preset. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	int32 ChargeClicks = 10;

	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float AimClickDegrees = 3.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FName ChargeClickFeelPreset = TEXT("ChargeTick");

	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FName AimClickFeelPreset = TEXT("AimTick");

	/** Height of the arm's pivot above the catapult's origin, in cm. Matches the CatapultBase model. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmPivotHeight = 205.f;

	/** Where the knight sits, from the arm pivot along the arm, in cm: X is out of
	 *  the bowl, Z is along the arm. Matches the bowl in the CatapultArm model. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FVector CupOffset = FVector(88.f, 0.f, 392.f);

	/** How far the arm leans back while resting, in degrees from upright. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmRestLeanDegrees = 78.f;

	/** How far the arm leans back at a full meter, in degrees from upright. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmWindupLeanDegrees = 88.f;

	/** Where the swing stops and the knight leaves, in degrees (negative leans forward). */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmReleaseLeanDegrees = -15.f;

	/** Length of the swing from release press to the knight leaving, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmSwingSeconds = 0.14f;

	/** Time for the arm to settle back to rest after the launch, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float ArmReturnSeconds = 0.7f;

	/** How much the arm trembles at a full meter, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float WindupTrembleDegrees = 1.2f;

	/** Speed of the tremble, in shakes per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float WindupTrembleHz = 18.f;

	/** Aim arrow length at an empty and a full meter (1 = model length). */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FVector2D AimArrowScaleRange = FVector2D(0.8f, 1.5f);

	/** Gap between the knight and the start of the arrow, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	float AimArrowGap = 150.f;

	/** Debris burst style and tint thrown from the cup at launch (Project Settings > Feel). */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FName LaunchBurst = TEXT("Wood");

	UPROPERTY(Config, EditAnywhere, Category = "Catapult")
	FLinearColor LaunchBurstColor = FLinearColor::White;
};
