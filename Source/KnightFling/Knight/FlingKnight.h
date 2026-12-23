// The knight the player flings. While aiming he crouches in the catapult's bowl; once launched he is a
// physics ball flying down the road, steered left and right, bouncing and sliding until he stops. He follows
// the run's route round its bends by himself (see FFlingRoute for lane positions and speeds). He levels
// off under the flight ceiling so gates and the barracks roof never catch him. He owns his own look and
// moment-to-moment feel: picking the pose, somersaults off bounces, squash on impacts, dust on landings,
// the ring where he will land, and the dash and slam abilities. Dashing or slamming into something
// breakable is a smash: no speed lost and the charge comes back. Obstacles call ReceiveObstacleHit; the game mode listens to
// OnObstacleHit for coins and stats. Reads Project Settings > Knight Fling > Knight.
#pragma once

#include "CoreMinimal.h"
#include "Feel/FlingSpring.h"
#include "GameFramework/Actor.h"
#include "Road/FlingRoute.h"

#include "FlingKnight.generated.h"

class AFlingObstacle;
class UFlingKnightRig;
class UFlingLandingMarker;
class USphereComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnKnightObstacleHit, AFlingObstacle*, Obstacle, bool, bSmash);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKnightChargesChanged, int32, Charges);

UCLASS()
class KNIGHTFLING_API AFlingKnight : public AActor
{
	GENERATED_BODY()

public:
	AFlingKnight();

	/** Puts the knight in the cup with physics off, ready for the next launch. */
	void AttachToCup(USceneComponent* Cup);

	/** Leaves the cup at Velocity (cm/s) with this run's ability charges and bounciness (0 to 1). */
	void Launch(const FVector& Velocity, int32 AbilityCharges, float Bounciness);

	/** Ends the flight: abilities stop working; physics keeps it settling. */
	void EndFlight();

	/** Steers left (-1) to right (1) until told otherwise. */
	void SetSteer(float Axis);

	/** Forward burst. Returns false if no charge is left or the knight isn't flying. */
	bool TryDash();

	/** Straight down hard; the ground then bounces it back up. Returns false if it can't. */
	bool TrySlam();

	/** Applies an obstacle's impact to the knight's speed and tells listeners. */
	void ReceiveObstacleHit(AFlingObstacle& Obstacle);

	bool IsFlying() const { return bFlying; }
	bool HasStopped() const;
	int32 GetAbilityCharges() const { return AbilityCharges; }

	/** Where he is on the route: X along it, Y sideways, Z above the road, in cm. */
	const FVector& GetLanePosition() const { return LanePosition; }

	/** His speed along the road, sideways and away from its surface, in cm/s. */
	FVector GetLaneVelocity() const { return RoadPoint.VelocityToLane(GetVelocity()); }

	/** The road under him. */
	const FFlingRoadPoint& GetRoadPoint() const { return RoadPoint; }

	UPROPERTY(BlueprintAssignable, Category = "Knight")
	FOnKnightObstacleHit OnObstacleHit;

	UPROPERTY(BlueprintAssignable, Category = "Knight")
	FOnKnightChargesChanged OnChargesChanged;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBodyHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

	void HandleGroundImpact(const FHitResult& Hit, float IntoSpeed);
	void BounceOutOfSlam(const FHitResult& Hit);
	const FFlingRoute& GetRoute() const;
	/** Finds him on the route and turns his flight with the road's bend. */
	void FollowRoad(float DeltaSeconds);
	void ApplyExtraGravity();
	void ApplySteering(float DeltaSeconds);
	void LevelOffUnderCeiling(float DeltaSeconds);
	void ClampSpeed();
	void UpdateStopTimer(float DeltaSeconds);
	void UpdateLook(float DeltaSeconds);
	void UpdateTilt(float DeltaSeconds);
	FName ChoosePose() const;
	void StartSomersault();
	bool IsSliding() const;
	/** Dashing or slamming: breaks what it hits. */
	bool IsPowered() const;
	void SetVelocity(const FVector& Velocity);
	/** Puts him back to this far before an obstacle if he is already past that point, without sideways drift. */
	void StopInFrontOf(const AFlingObstacle& Obstacle, float DistanceCm);
	void SetLaneVelocity(const FVector& Velocity) { SetVelocity(RoadPoint.VelocityToWorld(Velocity)); }
	void SetCharges(int32 NewCharges);
	void Squash(float Amount);
	bool IsGrounded() const;
	FLinearColor GetSurfaceColor(const FHitResult& Hit) const;

	UPROPERTY(VisibleAnywhere, Category = "Knight")
	TObjectPtr<USphereComponent> Body;

	/** Scales for squash and stretch. */
	UPROPERTY(VisibleAnywhere, Category = "Knight")
	TObjectPtr<USceneComponent> SquashRoot;

	/** The visible knight; tips along the arc and somersaults. */
	UPROPERTY(VisibleAnywhere, Category = "Knight")
	TObjectPtr<UFlingKnightRig> Rig;

	UPROPERTY(VisibleAnywhere, Category = "Knight")
	TObjectPtr<UFlingLandingMarker> LandingMarker;

	FFlingRoadPoint RoadPoint;
	FVector LanePosition = FVector::ZeroVector;
	bool bFlying = false;
	bool bSlamming = false;
	int32 AbilityCharges = 0;
	int32 MaxCharges = 0;
	float Steer = 0.f;
	float StoppedSeconds = 0.f;
	float LastGroundContactTime = -1.f;
	float LastImpactFeedbackTime = -1.f;
	float GroundedSeconds = 0.f;
	float DashPoseLeft = 0.f;
	/** Time into the somersault; negative when not somersaulting. */
	float SomersaultTime = -1.f;
	/** Smoothed body tip, in degrees (positive = nose up), and how far it has sunk to slide, in cm. */
	float TipDegrees = 0.f;
	float SunkCm = 0.f;
	FVector PreviousVelocity = FVector::ZeroVector;
	FFlingSpring SquashSpring;
};
