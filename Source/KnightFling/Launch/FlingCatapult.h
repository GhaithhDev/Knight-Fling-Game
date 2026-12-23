// The wooden catapult at the start of the track. While aiming, an arrow shows the launch angle;
// winding up pulls the arm back (further and shakier as the meter fills) and stretches the arrow.
// Releasing swings the arm forward, and when it reaches the top the knight leaves the cup
// (OnArmReleased) with a burst of splinters. Reads Project Settings > Knight Fling > Launch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Launch/LaunchMeter.h"
#include "Settings/FlingLaunchSettings.h"

#include "FlingCatapult.generated.h"

class UFlingModelComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCatapultArmReleased);

/** What the player locked in when they released. */
USTRUCT(BlueprintType)
struct FLaunchRelease
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	FLaunchGrade Grade;

	/** Meter value at release, 0 to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	float Meter = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Launch")
	FVector Direction = FVector::ForwardVector;
};

UCLASS()
class KNIGHTFLING_API AFlingCatapult : public AActor
{
	GENERATED_BODY()

public:
	AFlingCatapult();

	/** Arm at rest, aim back to the start angle, arrow showing. */
	void ResetForAim();

	/** Tilts the aim; Axis is -1 to 1 (up is positive). */
	void AddAim(float Axis, float DeltaSeconds);

	/** Hides the arrow where aiming makes no sense (the shop). ResetForAim shows it again. */
	void ShowAimArrow(bool bShow);

	void StartCharging();

	/** Locks in the meter and starts the swing. OnArmReleased fires when the knight should leave. */
	FLaunchRelease ReleaseCharge();

	float GetMeterValue() const { return Meter.GetValue(); }
	USceneComponent* GetCup() const { return Cup; }

	UPROPERTY(BlueprintAssignable, Category = "Catapult")
	FOnCatapultArmReleased OnArmReleased;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	enum class EArmState : uint8
	{
		Resting,
		Charging,
		Swinging,
		Returning
	};

	void ShowModels();
	void TickArm(float DeltaSeconds);
	void FinishSwing();
	void SetArmLean(float Degrees);
	void UpdateAimArrow();
	/** Plays the preset when Step differs from the last click. */
	void ClickRatchet(int32 Step, FName FeelPreset, float Intensity);
	FVector GetAimDirection() const;

	UPROPERTY(VisibleAnywhere, Category = "Catapult")
	TObjectPtr<UFlingModelComponent> BaseModel;

	/** Rotates to lean the arm; positive pitch leans it back. */
	UPROPERTY(VisibleAnywhere, Category = "Catapult")
	TObjectPtr<USceneComponent> ArmPivot;

	UPROPERTY(VisibleAnywhere, Category = "Catapult")
	TObjectPtr<UFlingModelComponent> ArmModel;

	/** Where the knight sits. */
	UPROPERTY(VisibleAnywhere, Category = "Catapult")
	TObjectPtr<USceneComponent> Cup;

	UPROPERTY(VisibleAnywhere, Category = "Catapult")
	TObjectPtr<UFlingModelComponent> AimArrow;

	EArmState ArmState = EArmState::Resting;
	FLaunchMeter Meter;
	float AimDegrees = 0.f;
	float ArmLean = 0.f;
	float SwingFromLean = 0.f;
	float StateSeconds = 0.f;
	int32 RatchetStep = 0;
};
