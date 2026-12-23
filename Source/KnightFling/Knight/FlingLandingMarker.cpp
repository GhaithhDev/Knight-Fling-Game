#include "Knight/FlingLandingMarker.h"

#include "Art/FlingModelNames.h"
#include "Engine/World.h"
#include "Road/FlingRoute.h"
#include "Settings/FlingKnightSettings.h"

namespace
{
	/** Height the ring floats above the ground, in cm, clear of flagstones and mud. */
	constexpr float RingHeight = 6.f;

	/** Guesses at the landing spot. Each one corrects the last for the road rising or dropping before it. */
	constexpr int32 Guesses = 3;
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

void UFlingLandingMarker::Predict(bool bAirborne, const FFlingRoute& Route, const FVector& Position, const FVector& Velocity)
{
	const UFlingKnightSettings* Settings = GetDefault<UFlingKnightSettings>();
	const float Gravity = Settings->ExtraGravity - GetWorld()->GetGravityZ();
	const FFlingRoadPoint Here = Route.GetPoint(Position.X);
	FFlingRoadPoint Landing = Here;
	float Seconds = 0.f;
	for (int32 Guess = 0; Guess < Guesses; ++Guess)
	{
		// Lane heights assume the slope he is over goes on; Rise is how much higher the road really is there.
		const float Rise = Landing.Location.Z - Here.Location.Z - Velocity.X * Seconds * Here.Grade;
		const float Height = FMath::Max(Position.Z - Settings->BodyRadius - Rise, 0.f);
		Seconds = (Velocity.Z + FMath::Sqrt(FMath::Square(Velocity.Z) + 2.f * Gravity * Height)) / Gravity;
		Landing = Route.GetPoint(Position.X + Velocity.X * Seconds);
	}

	const bool bShow = bAirborne && Settings->bShowLandingMarker && Seconds > Settings->MarkerMinSeconds;
	SetVisibility(bShow);
	if (bShow)
	{
		const float Scale = FMath::Lerp(Settings->MarkerScale.X, Settings->MarkerScale.Y, FMath::Min(Seconds / Settings->MarkerFullSeconds, 1.f));
		SetWorldLocationAndRotation(Landing.ToWorld(Position.Y, RingHeight), Landing.GetRotation());
		SetWorldScale3D(FVector(Scale, Scale, 1.f));
	}
}
