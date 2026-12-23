// Knight tunables: the physics body, steering, when a run counts as stopped, the dash and slam abilities,
// smashes, the landing marker, ground impacts, the flight ceiling, and the pose, somersault and squash look. Project Settings > Knight Fling > Knight.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingKnightSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Knight"))
class KNIGHTFLING_API UFlingKnightSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	/** Radius of the knight's collision ball, in cm. The body is drawn around it. */
	UPROPERTY(Config, EditAnywhere, Category = "Body")
	float BodyRadius = 45.f;

	/** Extra pull downward on top of normal gravity, in cm/s². Makes arcs snappier. */
	UPROPERTY(Config, EditAnywhere, Category = "Body")
	float ExtraGravity = 600.f;

	/** Air drag (physics linear damping). Higher slows the knight in flight. */
	UPROPERTY(Config, EditAnywhere, Category = "Body")
	float AirDrag = 0.02f;

	/** Sliding friction against the ground (0 = ice). */
	UPROPERTY(Config, EditAnywhere, Category = "Body")
	float GroundFriction = 0.4f;

	/** Speed cap, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Body")
	float MaxSpeed = 9000.f;

	/** The knight never flies higher than this, in cm, so every gate and the barracks roof clear him. A
	 *  steeper or stronger launch levels off here instead. Keep it below the arches (1300 cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Flight Ceiling")
	float FlightCeiling = 1100.f;

	/** Share of the climb lost to the ceiling that becomes forward speed (0 = lost, 1 = all kept). */
	UPROPERTY(Config, EditAnywhere, Category = "Flight Ceiling")
	float CeilingForwardShare = 0.6f;

	/** Off = the knight only ever flies straight down the middle of the lane. */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	bool bSteeringEnabled = true;

	/** Sideways speed at full steer, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float SteerSpeed = 950.f;

	/** How quickly he picks up and drops sideways speed (higher = snappier). */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float SteerSharpness = 7.f;

	/** Farthest he can steer from the middle of the lane, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float LaneHalfWidth = 265.f;

	/** How late he eases off before the lane's edge (higher = later and harder). */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float EdgeSharpness = 9.f;

	/** Lean and turn into a full-speed steer, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float BankDegrees = 34.f;

	UPROPERTY(Config, EditAnywhere, Category = "Steering")
	float BankTurnDegrees = 14.f;

	/** A bend in the road that swings him round this fast makes him lean as much as a full steer, in degrees per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Steering", meta = (ClampMin = "1"))
	float FullBendDegreesPerSecond = 45.f;

	/** Below this speed on the ground the knight counts as stopping, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Stopping")
	float StopSpeed = 160.f;

	/** How long the knight must stay that slow for the run to end, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Stopping")
	float StopSeconds = 0.6f;

	/** A contact counts as ground when its surface faces up at least this much (1 = flat). */
	UPROPERTY(Config, EditAnywhere, Category = "Stopping")
	float GroundNormalZ = 0.6f;

	/** Speed the dash adds forward, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Dash")
	float DashForwardSpeed = 1500.f;

	/** The dash lifts the knight to at least this upward speed, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Dash")
	float DashMinUpSpeed = 450.f;

	/** Visual stretch on dash (1.2 = 20% longer for a moment). */
	UPROPERTY(Config, EditAnywhere, Category = "Dash")
	float DashStretch = 1.3f;

	UPROPERTY(Config, EditAnywhere, Category = "Dash")
	FName DashFeelPreset = TEXT("Dash");

	/** Downward speed the slam sets, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Slam")
	float SlamDownSpeed = 3200.f;

	/** Upward speed when a slam hits the ground, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Slam")
	float SlamBounceUpSpeed = 1800.f;

	/** Multiplies forward speed when a slam hits the ground. */
	UPROPERTY(Config, EditAnywhere, Category = "Slam")
	float SlamBounceForwardScale = 1.05f;

	UPROPERTY(Config, EditAnywhere, Category = "Slam")
	FName SlamFeelPreset = TEXT("Slam");

	UPROPERTY(Config, EditAnywhere, Category = "Slam")
	FName SlamImpactFeelPreset = TEXT("SlamImpact");

	/** Forward speed a smash adds (dashing or slamming into something breakable), in cm/s. A smash also
	 *  costs no speed and hands the charge back. */
	UPROPERTY(Config, EditAnywhere, Category = "Smash")
	float SmashForwardAdd = 90.f;

	/** Played on top of the obstacle's own feedback. */
	UPROPERTY(Config, EditAnywhere, Category = "Smash")
	FName SmashFeelPreset = TEXT("Smash");

	/** Ring on the ground where the knight will come down. Off hides it. */
	UPROPERTY(Config, EditAnywhere, Category = "Landing Marker")
	bool bShowLandingMarker = true;

	/** Ring size as he touches down (X) and MarkerFullSeconds before (Y). 1 = 2 m across. */
	UPROPERTY(Config, EditAnywhere, Category = "Landing Marker")
	FVector2D MarkerScale = FVector2D(0.7f, 1.9f);

	/** Time to landing that gives the largest ring, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Landing Marker")
	float MarkerFullSeconds = 1.4f;

	/** The ring hides when he lands sooner than this, in seconds, so tiny hops don't make it flicker. */
	UPROPERTY(Config, EditAnywhere, Category = "Landing Marker")
	float MarkerMinSeconds = 0.12f;

	/** Slower hits into the ground than this make no feedback, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	float MinImpactSpeed = 350.f;

	/** Hits at least this fast use the big impact preset, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	float BigImpactSpeed = 1800.f;

	/** Shortest gap between two impact effects, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	float ImpactCooldownSeconds = 0.12f;

	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	FName SmallImpactFeelPreset = TEXT("GroundImpactSmall");

	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	FName BigImpactFeelPreset = TEXT("GroundImpactBig");

	/** Debris burst style for dust (tinted like the ground hit). */
	UPROPERTY(Config, EditAnywhere, Category = "Ground Impact")
	FName DustBurst = TEXT("Dust");

	/** Seconds to blend between two poses. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float PoseBlendSeconds = 0.16f;

	/** How long the sword-forward dash pose is held, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float DashPoseSeconds = 0.38f;

	/** On the ground for this long, the knight drops to his belly and slides, in seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SlidePoseSeconds = 0.15f;

	/** How far the body sinks to lie on the ground when sliding, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SlideDropCm = 22.f;

	/** Share of the flight direction the body tips toward (0 = always level, 1 = points along the arc). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float FlightTipShare = 0.45f;

	/** How fast the body tips and sinks (higher = faster). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float TipSharpness = 9.f;

	/** Seconds for the forward somersault after bouncing off the ground or an obstacle. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SomersaultSeconds = 0.55f;

	/** Smallest change of speed in one frame that swings the plume and skirt, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float ClothJoltSpeed = 250.f;

	/** Squash per cm/s of impact speed (0.0002 = a 1000 cm/s hit squashes 20%). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SquashPerImpactSpeed = 0.0002f;

	/** Most an impact can squash the knight (0.4 = 40% shorter). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float MaxSquash = 0.4f;

	/** Squash spring speed, in wobbles per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SquashSpringHz = 2.5f;

	/** Squash spring damping (0 = wobbles forever, 1 = no overshoot). */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	float SquashSpringDamping = 0.35f;
};
