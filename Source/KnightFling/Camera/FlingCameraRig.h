// The game's only camera, always looking down the road, round its bends and along its slopes. While aiming it sits behind and above the
// catapult's bowl; in the shop it steps aside so the upgrade rows have room; in flight it chases the
// knight from behind and above, tilting down as he climbs so the next landing stays in view, and
// widening with speed. The chase follows the knight's position only: his tumbling never turns the
// camera. Shake and FOV kicks come from the feel subsystem.
// Reads Project Settings > Knight Fling > Camera.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Road/FlingRoute.h"

#include "FlingCameraRig.generated.h"

class AFlingKnight;
class UCameraComponent;
class UFlingSpeedLinesComponent;
struct FCatapultView;

UCLASS()
class KNIGHTFLING_API AFlingCameraRig : public AActor
{
	GENERATED_BODY()

public:
	AFlingCameraRig();

	/** Cuts to the aiming view (call it behind a fade). */
	void FrameCatapult(AActor* Catapult);

	/** Cuts to the shop view of the catapult (call it behind a fade). */
	void FrameWorkshop(AActor* Catapult);

	/** Glides in behind the knight and follows him. */
	void FollowFlight(AFlingKnight* InKnight);

	virtual void Tick(float DeltaSeconds) override;

private:
	enum class EFraming : uint8
	{
		Aim,
		Workshop,
		Flight
	};

	/** Where the camera wants to be before shake and sway. */
	struct FView
	{
		/** In the lane: along the route, sideways, and above the road. */
		FVector Location = FVector::ZeroVector;
		/** Pitch and yaw away from the way the road runs, in degrees. */
		FVector2D Tilt = FVector2D::ZeroVector;
		float Roll = 0.f;
		float Fov = 80.f;
		/** 0 when slow, 1 at full speed. */
		float SpeedAlpha = 0.f;
	};

	void Frame(AActor* NewTarget, EFraming NewFraming);
	FView GetWantedView() const;
	FView GetCatapultView(const FCatapultView& View) const;
	FView GetFlightView() const;
	void Follow(const FView& Wanted, float GameDelta, float RealDelta);
	void ApplyView();
	/** The way the road runs from under the camera to a little ahead of it. */
	FRotator GetRoadDirection() const;
	const FFlingRoute& GetRoute() const;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UFlingSpeedLinesComponent> SpeedLines;

	TWeakObjectPtr<AActor> Target;
	/** Set while following a flight. */
	TWeakObjectPtr<AFlingKnight> Knight;
	EFraming Framing = EFraming::Aim;
	FView Smoothed;
	float RealTime = 0.f;
	bool bSnapNext = true;
};
