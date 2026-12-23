// The cream streaks that rush past the edges of the view when the knight is fast. They live in front of
// the camera, keep clear of the middle of the picture, and thin out to nothing as he slows.
// Reads Project Settings > Knight Fling > Camera (Speed Lines).
#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"

#include "FlingSpeedLinesComponent.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingSpeedLinesComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UFlingSpeedLinesComponent();

	/** SpeedAlpha is 0 (slow) to 1 (full speed). */
	void Advance(float SpeedAlpha, float DeltaSeconds);

protected:
	virtual void BeginPlay() override;

private:
	struct FLine
	{
		/** Angle around the view and distance from its middle. */
		float Angle = 0.f;
		float Radius = 0.f;
		/** Distance ahead of the camera, in cm. */
		float Depth = 0.f;
	};

	void Place(FLine& Line) const;

	TArray<FLine> Lines;
};
