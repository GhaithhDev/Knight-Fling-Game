#include "Knight/FlingLandingMarker.h"

#include "Art/FlingModelNames.h"
#include "Engine/World.h"
#include "Settings/FlingKnightSettings.h"

namespace
{
	/** Height the ring floats above the ground, in cm, clear of flagstones and mud. */
	constexpr float RingHeight = 6.f;
}

UFlingLandingMarker::UFlingLandingMarker()
{
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetCastShadow(false);
	SetVisibility(false);
}

void UFlingLandingMarker::BeginPlay()
{
	Super::BeginPlay();
	SetModel(FlingModels::LandingRing, EFlingInk::None);
}

void UFlingLandingMarker::Predict(bool bAirborne, const FVector& Location, const FVector& Velocity)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	const float Gravity = Settings->ExtraGravity - GetWorld()->GetGravityZ();
	const float Height = FMath::Max(Location.Z - Settings->BodyRadius, 0.f);
	const float Seconds = (Velocity.Z + FMath::Sqrt(FMath::Square(Velocity.Z) + 2.f * Gravity * Height)) / Gravity;

	const bool bShow = bAirborne && Settings->bShowLandingMarker && Seconds > Settings->MarkerMinSeconds;
	SetVisibility(bShow);
	if (bShow)
	{
		const float Scale = FMath::Lerp(Settings->MarkerScale.X, Settings->MarkerScale.Y, FMath::Min(Seconds / Settings->MarkerFullSeconds, 1.f));
		SetWorldLocation(FVector(Location.X + Velocity.X * Seconds, Location.Y, RingHeight));
		SetWorldScale3D(FVector(Scale, Scale, 1.f));
	}
}
