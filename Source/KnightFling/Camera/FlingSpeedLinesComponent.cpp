#include "Camera/FlingSpeedLinesComponent.h"

#include "Art/FlingArtSubsystem.h"
#include "Art/FlingInk.h"
#include "Art/FlingModelNames.h"
#include "Engine/World.h"
#include "Settings/FlingCameraSettings.h"

namespace
{
	/** The SpeedLine model is 200 cm long and 2 cm thick. */
	constexpr float ModelLength = 200.f;
	constexpr float ModelThickness = 2.f;
}

UFlingSpeedLinesComponent::UFlingSpeedLinesComponent()
{
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetRenderCustomDepth(true);
	SetCustomDepthStencilValue(static_cast<int32>(EFlingInk::None));
}

void UFlingSpeedLinesComponent::BeginPlay()
{
	Super::BeginPlay();
	SetStaticMesh(GetWorld()->GetSubsystem<UFlingArtSubsystem>()->GetMesh(FlingModels::SpeedLine));

	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	Lines.SetNum(Settings->SpeedLineCount);
	for (FLine& Line : Lines)
	{
		Place(Line);
		Line.Depth = FMath::FRandRange(Settings->SpeedLineDepth.X, Settings->SpeedLineDepth.Y);
		AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
	}
}

void UFlingSpeedLinesComponent::Place(FLine& Line) const
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	Line.Angle = FMath::FRandRange(0.f, 2.f * PI);
	Line.Radius = FMath::FRandRange(Settings->SpeedLineRadius.X, Settings->SpeedLineRadius.Y);
	Line.Depth = Settings->SpeedLineDepth.Y;
}

void UFlingSpeedLinesComponent::Advance(float SpeedAlpha, float DeltaSeconds)
{
	const UFlingCameraSettings* Settings = GetDefault<UFlingCameraSettings>();
	const float Strength = FMath::Clamp((SpeedAlpha - Settings->SpeedLineStart) / FMath::Max(1.f - Settings->SpeedLineStart, 0.01f), 0.f, 1.f);
	SetVisibility(Strength > 0.f);
	if (Strength <= 0.f)
	{
		return;
	}

	const FVector Scale(Settings->SpeedLineSize.X * Strength / ModelLength, Settings->SpeedLineSize.Y * Strength / ModelThickness, Settings->SpeedLineSize.Y * Strength / ModelThickness);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		FLine& Line = Lines[Index];
		Line.Depth -= Settings->SpeedLineRush * SpeedAlpha * DeltaSeconds;
		if (Line.Depth < Settings->SpeedLineDepth.X)
		{
			Place(Line);
		}
		// The view is wider than it is tall, so the ring of streaks is too.
		const FVector Location(Line.Depth, FMath::Cos(Line.Angle) * Line.Radius * 1.5f, FMath::Sin(Line.Angle) * Line.Radius);
		UpdateInstanceTransform(Index, FTransform(FQuat::Identity, Location, Scale), false, Index == Lines.Num() - 1, true);
	}
}
