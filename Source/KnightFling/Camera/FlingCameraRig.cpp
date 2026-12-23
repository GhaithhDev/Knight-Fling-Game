#include "Camera/FlingCameraRig.h"

#include "Camera/CameraComponent.h"
#include "Camera/FlingSpeedLinesComponent.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Misc/App.h"
#include "Settings/FlingCameraSettings.h"

namespace
{
	/** Fraction to move toward a target this frame for a given sharpness (frame-rate independent). */
	float SmoothAlpha(float Sharpness, float DeltaSeconds)
	{
		return 1.f - FMath::Exp(-Sharpness * DeltaSeconds);
	}

	/** Offsets the noise channels so the axes don't shake in step. */
	constexpr float NoiseSeedY = 11.3f;
	constexpr float NoiseSeedZ = 47.9f;
	constexpr float NoiseSeedRoll = 83.1f;
}

AFlingCameraRig::AFlingCameraRig()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	SetRootComponent(Camera);

	SpeedLines = CreateDefaultSubobject<UFlingSpeedLinesComponent>(TEXT("SpeedLines"));
	SpeedLines->SetupAttachment(Camera);
}

void AFlingCameraRig::FrameCatapult(AActor* Catapult)
{
	Frame(Catapult, EFraming::Aim);
	bSnapNext = true;
}

void AFlingCameraRig::FrameWorkshop(AActor* Catapult)
{
	Frame(Catapult, EFraming::Workshop);
	bSnapNext = true;
}

void AFlingCameraRig::FollowFlight(AActor* Knight)
{
	Frame(Knight, EFraming::Flight);
}

void AFlingCameraRig::Frame(AActor* NewTarget, EFraming NewFraming)
{
	Target = NewTarget;
	Framing = NewFraming;
}

void AFlingCameraRig::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Target.IsValid())
	{
		return;
	}
	// Real time, so the camera keeps moving and shaking through hit-stop freezes.
	const float RealDelta = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.1f);
	RealTime += RealDelta;

	const FView Wanted = GetWantedView();
	if (bSnapNext)
	{
		Smoothed = Wanted;
		bSnapNext = false;
	}
	else
	{
		Follow(Wanted, DeltaSeconds, RealDelta);
	}
	ApplyView();
	SpeedLines->Advance(Smoothed.SpeedAlpha, DeltaSeconds);
}

AFlingCameraRig::FView AFlingCameraRig::GetWantedView() const
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	switch (Framing)
	{
	case EFraming::Aim:
		return GetCatapultView(Settings->AimView);
	case EFraming::Workshop:
		return GetCatapultView(Settings->WorkshopView);
	default:
		return GetFlightView();
	}
}

AFlingCameraRig::FView AFlingCameraRig::GetCatapultView(const FCatapultView& View) const
{
	const FRotator Rotation = (View.LookOffset - View.CameraOffset).Rotation();
	FView Result;
	Result.Location = Target->GetActorLocation() + View.CameraOffset;
	Result.Tilt = FVector2D(Rotation.Pitch, Rotation.Yaw);
	Result.Fov = GetDefault<UFlingCameraSettings>()->CatapultFov;
	return Result;
}

AFlingCameraRig::FView AFlingCameraRig::GetFlightView() const
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	const FVector Knight = Target->GetActorLocation();

	FView Result;
	Result.SpeedAlpha = FMath::Clamp(Target->GetVelocity().Size() / Settings->SpeedForFullZoom, 0.f, 1.f);
	const float Distance = FMath::Lerp(Settings->FlightDistanceRange.X, Settings->FlightDistanceRange.Y, Result.SpeedAlpha);
	const float Height = FMath::Max(Knight.Z + Settings->FlightHeight, Settings->MinCameraHeight);
	Result.Location = FVector(Knight.X - Distance, Knight.Y * Settings->FollowSideShare, Height);

	const float HighAlpha = FMath::Clamp(Knight.Z / Settings->LookDownHeight, 0.f, 1.f);
	Result.Tilt = FVector2D(-FMath::Lerp(Settings->LookDownDegrees.X, Settings->LookDownDegrees.Y, HighAlpha), 0.f);
	Result.Roll = FMath::Clamp(Target->GetVelocity().Y / Settings->SteerRollSpeed, -1.f, 1.f) * Settings->SteerRollDegrees;
	Result.Fov = Settings->FlightFov + Settings->SpeedFov * Result.SpeedAlpha;
	return Result;
}

void AFlingCameraRig::Follow(const FView& Wanted, float GameDelta, float RealDelta)
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();

	// Match most of the knight's speed first, then close the gap that is left. Easing alone would leave
	// him smaller and smaller on screen the faster he flies.
	Smoothed.Location.X += Target->GetVelocity().X * Settings->FollowVelocityShare * GameDelta;
	Smoothed.Location.Z += Target->GetVelocity().Z * Settings->FollowClimbShare * GameDelta;

	const float Forward = SmoothAlpha(Settings->FollowSharpnessForward, RealDelta);
	const float Up = SmoothAlpha(Settings->FollowSharpnessUp, RealDelta);
	const float Zoom = SmoothAlpha(Settings->ZoomSharpness, RealDelta);
	Smoothed.Location.X = FMath::Lerp(Smoothed.Location.X, Wanted.Location.X, Forward);
	Smoothed.Location.Y = FMath::Lerp(Smoothed.Location.Y, Wanted.Location.Y, Forward);
	Smoothed.Location.Z = FMath::Lerp(Smoothed.Location.Z, Wanted.Location.Z, Up);
	Smoothed.Tilt = FMath::Lerp(Smoothed.Tilt, Wanted.Tilt, Zoom);
	Smoothed.Roll = FMath::Lerp(Smoothed.Roll, Wanted.Roll, Zoom);
	Smoothed.Fov = FMath::Lerp(Smoothed.Fov, Wanted.Fov, Zoom);
	Smoothed.SpeedAlpha = FMath::Lerp(Smoothed.SpeedAlpha, Wanted.SpeedAlpha, Zoom);
}

void AFlingCameraRig::ApplyView()
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	const UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this);
	const float Shake = Feel ? Feel->GetShakeAmount() : 0.f;
	const float FovKick = Feel ? Feel->GetFovKick() : 0.f;

	const float NoiseTime = RealTime * Settings->ShakeFrequency;
	FVector Offset(0.f,
		FMath::PerlinNoise1D(NoiseTime + NoiseSeedY) * Settings->ShakeOffsetCm * Shake,
		FMath::PerlinNoise1D(NoiseTime + NoiseSeedZ) * Settings->ShakeOffsetCm * Shake);
	float Roll = Smoothed.Roll + FMath::PerlinNoise1D(NoiseTime + NoiseSeedRoll) * Settings->ShakeRollDegrees * Shake;

	if (Framing != EFraming::Flight)
	{
		// A slow sway so the camera is never dead still while the player aims or shops.
		const float Phase = RealTime * Settings->IdleSwayHz * 2.f * PI;
		Offset.Y += FMath::Sin(Phase) * Settings->IdleSwayCm;
		Offset.Z += FMath::Cos(Phase) * Settings->IdleSwayCm * 0.5f;
		Roll += FMath::Sin(Phase) * Settings->IdleSwayDegrees;
	}

	SetActorLocationAndRotation(Smoothed.Location + Offset, FRotator(Smoothed.Tilt.X, Smoothed.Tilt.Y, Roll));
	Camera->SetFieldOfView(Smoothed.Fov + FovKick);
}
