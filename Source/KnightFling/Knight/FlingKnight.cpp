#include "Knight/FlingKnight.h"

#include "Components/SphereComponent.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "Feel/FlingDebris.h"
#include "Feel/FlingEasing.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Knight/FlingKnightRig.h"
#include "Knight/FlingLandingMarker.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingKnightSettings.h"
#include "Settings/FlingObstacleSettings.h"
#include "Settings/FlingRigSettings.h"
#include "Track/FlingObstacle.h"
#include "Track/FlingSurface.h"

namespace
{
	/** How recently a ground contact still counts as "on the ground", in seconds. */
	constexpr float GroundedGraceSeconds = 0.1f;

	/** The ground this close under the ball counts as touching it, in cm. */
	constexpr float RestingGap = 4.f;

	/** Least room under the ceiling used when working out how hard to brake a climb, in cm. */
	constexpr float MinCeilingRoom = 20.f;
}

AFlingKnight::AFlingKnight()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();

	Body = CreateDefaultSubobject<USphereComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->InitSphereRadius(Settings->BodyRadius);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Body->SetCollisionObjectType(ECC_PhysicsBody);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Body->SetGenerateOverlapEvents(true);
	Body->SetNotifyRigidBodyCollision(true);
	Body->SetSimulatePhysics(false);
	Body->BodyInstance.bUseCCD = true;

	// The ball never rotates (the rig does the turning), so he slides and loses speed instead of rolling forever.
	Body->BodyInstance.bLockXRotation = true;
	Body->BodyInstance.bLockYRotation = true;
	Body->BodyInstance.bLockZRotation = true;

	SquashRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SquashRoot"));
	SquashRoot->SetupAttachment(Body);

	Rig = CreateDefaultSubobject<UFlingKnightRig>(TEXT("Rig"));
	Rig->SetupAttachment(SquashRoot);

	LandingMarker = CreateDefaultSubobject<UFlingLandingMarker>(TEXT("LandingMarker"));
	LandingMarker->SetupAttachment(Body);
}

void AFlingKnight::BeginPlay()
{
	Super::BeginPlay();
	Body->OnComponentHit.AddDynamic(this, &AFlingKnight::HandleBodyHit);
}

void AFlingKnight::AttachToCup(USceneComponent* Cup)
{
	bFlying = false;
	bSlamming = false;
	Steer = 0.f;
	StoppedSeconds = 0.f;
	GroundedSeconds = 0.f;
	DashPoseLeft = 0.f;
	SomersaultTime = -1.f;
	TipDegrees = 0.f;
	SunkCm = 0.f;
	PreviousVelocity = FVector::ZeroVector;
	SquashSpring.Reset();
	RoadPoint = FFlingRoadPoint();
	LanePosition = FVector::ZeroVector;
	SquashRoot->SetRelativeRotation(FRotator::ZeroRotator);

	Body->SetSimulatePhysics(false);
	if (Cup)
	{
		AttachToComponent(Cup, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	Rig->SetPose(FlingPoses::Crouch, 0.f);
	SetCharges(0);
}

void AFlingKnight::Launch(const FVector& Velocity, int32 InAbilityCharges, float Bounciness)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();

	LanePosition = GetRoute().FindLane(GetActorLocation());
	LanePosition.Y = 0.f;
	RoadPoint = GetRoute().GetPoint(LanePosition.X);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(RoadPoint.ToWorld(0.f, LanePosition.Z), FRotator::ZeroRotator);

	// Bounciness changes with upgrades, so each launch gets a fresh material with this run's values.
	UPhysicalMaterial* Material = NewObject<UPhysicalMaterial>(this);
	Material->Friction = Settings->GroundFriction;
	Material->Restitution = FMath::Clamp(Bounciness, 0.f, 0.95f);
	Material->bOverrideFrictionCombineMode = true;
	Material->FrictionCombineMode = EFrictionCombineMode::Min;
	Material->bOverrideRestitutionCombineMode = true;
	Material->RestitutionCombineMode = EFrictionCombineMode::Max;
	Body->SetPhysMaterialOverride(Material);

	Body->SetLinearDamping(Settings->AirDrag);
	Body->SetSimulatePhysics(true);
	Body->BodyInstance.SetDOFLock(EDOFMode::SixDOF);
	SetVelocity(Velocity);

	bFlying = true;
	bSlamming = false;
	StoppedSeconds = 0.f;
	MaxCharges = InAbilityCharges;
	SetCharges(InAbilityCharges);
	Squash(-0.25f);
}

void AFlingKnight::EndFlight()
{
	bFlying = false;
	bSlamming = false;
	Steer = 0.f;
	SetCharges(0);
}

void AFlingKnight::SetSteer(float Axis)
{
	Steer = bFlying && GetDefault<UFlingKnightSettings>()->bSteeringEnabled ? FMath::Clamp(Axis, -1.f, 1.f) : 0.f;
}

bool AFlingKnight::TryDash()
{
	if (!bFlying || AbilityCharges <= 0)
	{
		return false;
	}
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();

	FVector Velocity = GetLaneVelocity();
	Velocity.X = FMath::Max(Velocity.X, 0.f) + Settings->DashForwardSpeed;
	Velocity.Z = FMath::Max(Velocity.Z, Settings->DashMinUpSpeed);
	SetLaneVelocity(Velocity);

	bSlamming = false;
	DashPoseLeft = Settings->DashPoseSeconds;
	SomersaultTime = -1.f;
	SetCharges(AbilityCharges - 1);
	SquashSpring.Set(1.f / Settings->DashStretch);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(Settings->DashFeelPreset, GetActorLocation(), 1.f, this);
	}
	return true;
}

bool AFlingKnight::TrySlam()
{
	if (!bFlying || bSlamming || AbilityCharges <= 0 || IsGrounded())
	{
		return false;
	}
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();

	FVector Velocity = GetLaneVelocity();
	Velocity.Z = -Settings->SlamDownSpeed;
	SetLaneVelocity(Velocity);

	bSlamming = true;
	DashPoseLeft = 0.f;
	SomersaultTime = -1.f;
	SetCharges(AbilityCharges - 1);
	SquashSpring.Set(1.25f);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(Settings->SlamFeelPreset, GetActorLocation());
	}
	return true;
}

void AFlingKnight::ReceiveObstacleHit(AFlingObstacle& Obstacle)
{
	if (!bFlying)
	{
		return;
	}
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	const FObstacleImpact& Impact = Obstacle.GetDefinition().Impact;
	const bool bSmash = Impact.bSmashable && IsPowered();

	FVector Velocity = GetLaneVelocity();
	Velocity.X = Velocity.X * (bSmash ? FMath::Max(Impact.ForwardSpeedScale, 1.f) : Impact.ForwardSpeedScale) + Impact.ForwardSpeedAdd;
	Velocity.X += bSmash ? Settings->SmashForwardAdd : 0.f;
	Velocity.Z *= Impact.VerticalSpeedScale;
	if (Impact.MinUpSpeed > 0.f)
	{
		// A slam bounces as high off a guard as off the ground.
		Velocity.Z = FMath::Max3<double>(Velocity.Z, Impact.MinUpSpeed, bSlamming ? Settings->SlamBounceUpSpeed : 0.f);
		bSlamming = false;
		StartSomersault();
	}
	SetLaneVelocity(Velocity);
	if (Impact.StopInFrontCm > 0.f)
	{
		StopInFrontOf(Obstacle, Impact.StopInFrontCm);
	}

	if (Impact.KnightSquash > 0.f)
	{
		Squash(Impact.KnightSquash);
	}
	SetCharges(FMath::Min(AbilityCharges + Impact.Charges + (bSmash ? 1 : 0), FMath::Max(MaxCharges, AbilityCharges)));
	if (UFlingFeelSubsystem* Feel = bSmash ? UFlingFeelSubsystem::Get(this) : nullptr)
	{
		Feel->Play(Settings->SmashFeelPreset, GetActorLocation());
	}
	OnObstacleHit.Broadcast(&Obstacle, bSmash);
}

void AFlingKnight::StopInFrontOf(const AFlingObstacle& Obstacle, float DistanceCm)
{
	const FVector Here = GetRoute().ToLane(GetActorLocation(), LanePosition.X);
	const FVector ObstacleLane = GetRoute().ToLane(Obstacle.GetActorLocation(), Here.X);
	LanePosition = FVector(FMath::Min(Here.X, ObstacleLane.X - DistanceCm), Here.Y, Here.Z);
	RoadPoint = GetRoute().GetPoint(LanePosition.X);
	SetActorLocation(RoadPoint.ToWorld(LanePosition.Y, LanePosition.Z), false, nullptr, ETeleportType::TeleportPhysics);
	SetLaneVelocity(FVector(0.f, 0.f, FMath::Min(GetLaneVelocity().Z, 0.f)));
}

bool AFlingKnight::HasStopped() const
{
	return bFlying && StoppedSeconds >= GetDefault<UFlingKnightSettings>()->StopSeconds;
}

void AFlingKnight::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Body->IsSimulatingPhysics())
	{
		FollowRoad(DeltaSeconds);
		ApplyExtraGravity();
		ApplySteering(DeltaSeconds);
		LevelOffUnderCeiling(DeltaSeconds);
		ClampSpeed();
		UpdateStopTimer(DeltaSeconds);
	}
	UpdateLook(DeltaSeconds);
	LandingMarker->Predict(bFlying && !IsSliding(), GetRoute(), LanePosition, GetLaneVelocity());
	PreviousVelocity = GetVelocity();
}

void AFlingKnight::HandleBodyHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	if (Hit.ImpactNormal.Z < Settings->GroundNormalZ)
	{
		return;
	}
	LastGroundContactTime = GetWorld()->GetTimeSeconds();

	if (bSlamming)
	{
		BounceOutOfSlam(Hit);
		return;
	}

	const float IntoSpeed = -FVector::DotProduct(PreviousVelocity, Hit.ImpactNormal);
	if (IntoSpeed >= Settings->MinImpactSpeed)
	{
		HandleGroundImpact(Hit, IntoSpeed);
	}
}

void AFlingKnight::HandleGroundImpact(const FHitResult& Hit, float IntoSpeed)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastImpactFeedbackTime < Settings->ImpactCooldownSeconds)
	{
		return;
	}
	LastImpactFeedbackTime = Now;

	// Strength 0 at the smallest impact that counts, 1 at a big one.
	const float Strength = FMath::GetMappedRangeValueClamped(
		FVector2D(Settings->MinImpactSpeed, Settings->BigImpactSpeed), FVector2D(0.f, 1.f), IntoSpeed);
	const bool bBig = IntoSpeed >= Settings->BigImpactSpeed;
	StartSomersault();

	Squash(FMath::Min(IntoSpeed * Settings->SquashPerImpactSpeed, Settings->MaxSquash));
	AFlingDebris::SpawnBurst(GetWorld(), Settings->DustBurst, Hit.ImpactPoint, GetSurfaceColor(Hit), 0.5f + Strength);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(bBig ? Settings->BigImpactFeelPreset : Settings->SmallImpactFeelPreset, Hit.ImpactPoint, 0.5f + 0.5f * Strength);
	}
}

void AFlingKnight::BounceOutOfSlam(const FHitResult& Hit)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	bSlamming = false;

	FVector Velocity = GetLaneVelocity();
	Velocity.X *= Settings->SlamBounceForwardScale;
	Velocity.Z = Settings->SlamBounceUpSpeed;
	SetLaneVelocity(Velocity);

	StartSomersault();
	Squash(Settings->MaxSquash);
	LastImpactFeedbackTime = GetWorld()->GetTimeSeconds();
	AFlingDebris::SpawnBurst(GetWorld(), Settings->DustBurst, Hit.ImpactPoint, GetSurfaceColor(Hit), 2.f);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(Settings->SlamImpactFeelPreset, Hit.ImpactPoint);
	}
}

const FFlingRoute& AFlingKnight::GetRoute() const
{
	return UFlingRoadSubsystem::Get(this)->GetRoute();
}

void AFlingKnight::FollowRoad(float DeltaSeconds)
{
	// Same speed along the road and across it as before, only pointing where the road now points.
	const FVector Velocity = GetVelocity();
	const float Along = FVector::DotProduct(Velocity, RoadPoint.Forward);
	const float Side = FVector::DotProduct(Velocity, RoadPoint.GetRight());

	LanePosition = GetRoute().ToLane(GetActorLocation(), LanePosition.X);
	RoadPoint = GetRoute().GetPoint(LanePosition.X);
	// Aim at the middle of the step he is about to take, or a bend would carry him a little outward every frame.
	RoadPoint.Forward = GetRoute().GetPoint(LanePosition.X + Along * DeltaSeconds * 0.5f).Forward;
	SetVelocity(RoadPoint.Forward * Along + RoadPoint.GetRight() * Side + FVector(0.f, 0.f, Velocity.Z));
}

void AFlingKnight::ApplyExtraGravity()
{
	Body->AddForce(FVector(0.f, 0.f, -GetDefault<UFlingKnightSettings>()->ExtraGravity), NAME_None, true);
}

void AFlingKnight::ApplySteering(float DeltaSeconds)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	FVector Velocity = GetLaneVelocity();
	// Ease off with the room left on each side, so the lane's edge feels like a cushion rather than a wall.
	// Past the edge the room is negative, which brings him back in.
	const float RoomLeft = Settings->LaneHalfWidth + LanePosition.Y;
	const float RoomRight = Settings->LaneHalfWidth - LanePosition.Y;
	const float Wanted = FMath::Clamp(Steer * Settings->SteerSpeed, -RoomLeft * Settings->EdgeSharpness, RoomRight * Settings->EdgeSharpness);
	Velocity.Y = FMath::FInterpTo(Velocity.Y, Wanted, DeltaSeconds, Settings->SteerSharpness);
	SetLaneVelocity(Velocity);
}

void AFlingKnight::LevelOffUnderCeiling(float DeltaSeconds)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	FVector Velocity = GetLaneVelocity();
	if (!bFlying || Velocity.Z <= 0.f)
	{
		return;
	}
	// Brake the climb at the steady rate that tops out exactly at the ceiling. Gravity alone is enough
	// for a normal arc; only launches that would overshoot get the extra, so they still leave the cup in
	// the direction the arrow showed and then bend over into a longer, flatter flight.
	const float Room = FMath::Max(Settings->FlightCeiling - LanePosition.Z, MinCeilingRoom);
	const float Gravity = Settings->ExtraGravity - GetWorld()->GetGravityZ();
	const float ExtraBrake = FMath::Square(Velocity.Z) / (2.f * Room) - Gravity;
	if (ExtraBrake <= 0.f)
	{
		return;
	}
	const float SlowedZ = FMath::Max(Velocity.Z - ExtraBrake * DeltaSeconds, 0.f);
	const float LostEnergy = FMath::Square(Velocity.Z) - FMath::Square(SlowedZ);
	Velocity.X = FMath::Sqrt(FMath::Square(FMath::Max(Velocity.X, 0.f)) + LostEnergy * Settings->CeilingForwardShare);
	Velocity.Z = SlowedZ;
	SetLaneVelocity(Velocity);
}

void AFlingKnight::ClampSpeed()
{
	const float MaxSpeed = GetDefault<UFlingKnightSettings>()->MaxSpeed;
	const FVector Velocity = GetVelocity();
	if (Velocity.SizeSquared() > FMath::Square(MaxSpeed))
	{
		SetVelocity(Velocity.GetSafeNormal() * MaxSpeed);
	}
}

void AFlingKnight::UpdateStopTimer(float DeltaSeconds)
{
	if (!bFlying)
	{
		return;
	}
	// Steering doesn't count as moving, or wiggling would keep a finished run going.
	const FVector Velocity = GetLaneVelocity();
	const bool bSlow = FVector2D(Velocity.X, Velocity.Z).Size() < GetDefault<UFlingKnightSettings>()->StopSpeed;
	StoppedSeconds = (bSlow && IsGrounded()) ? StoppedSeconds + DeltaSeconds : 0.f;
}

void AFlingKnight::UpdateLook(float DeltaSeconds)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	GroundedSeconds = IsGrounded() ? GroundedSeconds + DeltaSeconds : 0.f;
	DashPoseLeft = FMath::Max(DashPoseLeft - DeltaSeconds, 0.f);

	const FVector VelocityChange = GetVelocity() - PreviousVelocity;
	if (VelocityChange.SizeSquared() > FMath::Square(Settings->ClothJoltSpeed))
	{
		Rig->AddJolt(RoadPoint.VelocityToLane(VelocityChange));
	}
	Rig->SetPose(ChoosePose(), Settings->PoseBlendSeconds);
	Rig->Advance(DeltaSeconds, bFlying && !IsSliding());
	UpdateTilt(DeltaSeconds);

	SquashSpring.Tick(DeltaSeconds, Settings->SquashSpringHz, Settings->SquashSpringDamping);
	SquashRoot->SetRelativeScale3D(SquashSpring.ToSquashScale());
}

void AFlingKnight::UpdateTilt(float DeltaSeconds)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	const bool bInAir = bFlying && !IsSliding();

	const FVector Velocity = GetLaneVelocity();
	const float ArcDegrees = FMath::RadiansToDegrees(FMath::Atan2(Velocity.Z, FMath::Max(Velocity.X, 1.f)));
	const float WantedTip = bInAir && !bSlamming ? ArcDegrees * Settings->FlightTipShare : 0.f;
	TipDegrees = FMath::FInterpTo(TipDegrees, WantedTip, DeltaSeconds, Settings->TipSharpness);
	SunkCm = FMath::FInterpTo(SunkCm, IsSliding() ? Settings->SlideDropCm : 0.f, DeltaSeconds, Settings->TipSharpness);

	float SpinDegrees = 0.f;
	if (SomersaultTime >= 0.f)
	{
		SomersaultTime += DeltaSeconds;
		const float Alpha = SomersaultTime / Settings->SomersaultSeconds;
		SpinDegrees = 360.f * FlingEasing::Evaluate(EFlingEase::QuadOut, FMath::Min(Alpha, 1.f));
		if (Alpha >= 1.f || !bInAir)
		{
			SomersaultTime = -1.f;
			SpinDegrees = 0.f;
		}
	}
	// Rolling forward (+X) turns the top toward +X, which is negative pitch. A quaternion, because a
	// full turn passes straight up and down.
	const FQuat Tip(FVector::RightVector, FMath::DegreesToRadians(SpinDegrees - TipDegrees));
	// He leans into the road's own bends the way he leans into steering.
	const float BendShare = bInAir ? GetRoute().GetBend(LanePosition.X) * Velocity.X / FlingUnits::CmPerMeter / Settings->FullBendDegreesPerSecond : 0.f;
	const float SteerShare = FMath::Clamp(Velocity.Y / Settings->SteerSpeed + BendShare, -1.f, 1.f);
	const FQuat Bank = FRotator(0.f, SteerShare * Settings->BankTurnDegrees, SteerShare * Settings->BankDegrees).Quaternion();
	if (Body->IsSimulatingPhysics())
	{
		SquashRoot->SetRelativeRotation(RoadPoint.GetRotation());
	}
	Rig->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -SunkCm), Bank * Tip);
}

FName AFlingKnight::ChoosePose() const
{
	if (!Body->IsSimulatingPhysics())
	{
		return FlingPoses::Crouch;
	}
	if (bSlamming)
	{
		return FlingPoses::Slam;
	}
	if (DashPoseLeft > 0.f)
	{
		return FlingPoses::Dash;
	}
	return IsSliding() ? FlingPoses::Landed : FlingPoses::Flight;
}

void AFlingKnight::StartSomersault()
{
	// A bounce during a somersault finishes the one under way instead of snapping back to its start.
	if (SomersaultTime < 0.f)
	{
		SomersaultTime = 0.f;
	}
}

bool AFlingKnight::IsPowered() const
{
	return bSlamming || DashPoseLeft > 0.f;
}

bool AFlingKnight::IsSliding() const
{
	return GroundedSeconds >= GetDefault<UFlingKnightSettings>()->SlidePoseSeconds;
}

void AFlingKnight::SetVelocity(const FVector& Velocity)
{
	Body->SetPhysicsLinearVelocity(Velocity);
}

void AFlingKnight::SetCharges(int32 NewCharges)
{
	NewCharges = FMath::Max(NewCharges, 0);
	if (NewCharges == AbilityCharges)
	{
		return;
	}
	AbilityCharges = NewCharges;
	OnChargesChanged.Broadcast(AbilityCharges);
}

void AFlingKnight::Squash(float Amount)
{
	// Positive squashes, negative stretches.
	SquashSpring.Set(1.f - Amount);
}

bool AFlingKnight::IsGrounded() const
{
	if (LastGroundContactTime >= 0.f && GetWorld()->GetTimeSeconds() - LastGroundContactTime <= GroundedGraceSeconds)
	{
		return true;
	}
	// A body lying still stops reporting contacts, so also look for the ground right under him.
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, Body->GetScaledSphereRadius() + RestingGap);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	return GetWorld()->LineTraceTestByObjectType(Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

FLinearColor AFlingKnight::GetSurfaceColor(const FHitResult& Hit) const
{
	if (const IFlingSurface* Surface = Cast<IFlingSurface>(Hit.GetActor()))
	{
		return Surface->GetSurfaceColor(Hit.ImpactPoint);
	}
	return FLinearColor::White;
}
