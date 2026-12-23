// Camera tunables: the view over the catapult, the workshop view, the third-person chase behind the
// knight, zoom and FOV with speed, idle sway, shake and speed lines. The camera always looks down the
// road. Project Settings > Knight Fling > Camera.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingCameraSettings.generated.h"

/** A fixed view of the catapult. Both points are measured from the catapult's origin, in cm. */
USTRUCT(BlueprintType)
struct FCatapultView
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "View")
	FVector CameraOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "View")
	FVector LookOffset = FVector::ZeroVector;

	FCatapultView() = default;
	FCatapultView(const FVector& InCamera, const FVector& InLook) : CameraOffset(InCamera), LookOffset(InLook) {}
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Camera"))
class KNIGHTFLING_API UFlingCameraSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	/** Aiming: behind and above the bowl, the gatehouse framed between the timber posts. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult Views")
	FCatapultView AimView = FCatapultView(FVector(-930.f, 0.f, 520.f), FVector(400.f, 0.f, 325.f));

	/** Shop: the catapult to the left, leaving the right side free for the upgrade rows. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult Views")
	FCatapultView WorkshopView = FCatapultView(FVector(-1250.f, 330.f, 520.f), FVector(100.f, 560.f, 290.f));

	/** Gentle idle sway on the catapult views: position in cm, roll in degrees, speed in swings per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Catapult Views")
	float IdleSwayCm = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Catapult Views")
	float IdleSwayDegrees = 0.35f;

	UPROPERTY(Config, EditAnywhere, Category = "Catapult Views")
	float IdleSwayHz = 0.25f;

	/** Distance behind the knight when slow and at full speed, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	FVector2D FlightDistanceRange = FVector2D(400.f, 520.f);

	/** Knight speed that gives the full zoom out, FOV widening and speed lines, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	float SpeedForFullZoom = 6000.f;

	/** Height above the knight, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	float FlightHeight = 165.f;

	/** The camera never drops below this height, in cm, so the lane ahead stays readable while sliding. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	float MinCameraHeight = 215.f;

	/** How far the view tilts down with the knight at ground level and at LookDownHeight, in degrees.
	 *  Tilting further with height keeps the next landing in view on a high arc. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	FVector2D LookDownDegrees = FVector2D(9.f, 18.f);

	/** Knight height that gives the full look down, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Flight")
	float LookDownHeight = 1000.f;

	/** Follow tightness forward and up (higher = stiffer). Height is looser so bounces read. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float FollowSharpnessForward = 8.f;

	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float FollowSharpnessUp = 6.f;

	/** Share of the knight's speed the camera matches outright (0 = trails far behind when fast, 1 = no lag). */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float FollowVelocityShare = 0.82f;

	/** The same for climbing and falling: enough to keep him in the picture, low enough that bounces read. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float FollowClimbShare = 0.6f;

	/** Share of the knight's steering the camera follows (0 = stays on the middle of the lane, 1 = right behind him). */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float FollowSideShare = 0.72f;

	/** Roll into a full-speed steer, in degrees, and the sideways speed that counts as full, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float SteerRollDegrees = 2.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float SteerRollSpeed = 950.f;

	/** The camera looks at the road this far ahead of it, in cm: higher turns into bends and slopes earlier. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow", meta = (ClampMin = "100"))
	float RoadLookAhead = 1500.f;

	/** Roll into a bend of the road, in degrees, and the turn that counts as full, in degrees per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float BendRollDegrees = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Follow", meta = (ClampMin = "1"))
	float BendRollFullTurn = 45.f;

	/** How quickly distance, tilt and FOV settle. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow")
	float ZoomSharpness = 4.f;

	/** Horizontal field of view on the catapult and in flight, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Lens")
	float CatapultFov = 70.f;

	UPROPERTY(Config, EditAnywhere, Category = "Lens")
	float FlightFov = 80.f;

	/** Extra FOV at full speed, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Lens")
	float SpeedFov = 12.f;

	/** Shake at full trauma: position in cm, roll in degrees, speed in shakes per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Shake")
	float ShakeOffsetCm = 24.f;

	UPROPERTY(Config, EditAnywhere, Category = "Shake")
	float ShakeRollDegrees = 2.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Shake")
	float ShakeFrequency = 18.f;

	/** Cream streaks around the edges of the view at speed: how many, and the speed share where they start. */
	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	int32 SpeedLineCount = 34;

	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	float SpeedLineStart = 0.22f;

	/** Distance of the streaks from the middle of the view, nearest and farthest, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	FVector2D SpeedLineRadius = FVector2D(190.f, 330.f);

	/** Stretch of the lane ahead of the camera the streaks rush through, near and far end, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	FVector2D SpeedLineDepth = FVector2D(60.f, 1100.f);

	/** Length and thickness of a streak at full speed, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	FVector2D SpeedLineSize = FVector2D(420.f, 3.2f);

	/** How fast the streaks rush past at full speed, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Speed Lines")
	float SpeedLineRush = 3200.f;
};
