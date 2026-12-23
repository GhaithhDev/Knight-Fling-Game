// The ring on the ground where the knight will come down if nothing gets in the way. It closes in as he
// drops, so the player can line up a guard or a hay bale and time a slam.
// Reads Project Settings > Knight Fling > Knight > Landing Marker.
#pragma once

#include "CoreMinimal.h"
#include "Art/FlingModelComponent.h"

#include "FlingLandingMarker.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingLandingMarker : public UFlingModelComponent
{
	GENERATED_BODY()

public:
	UFlingLandingMarker();

	/** Moves the ring to the landing spot of a body at Location moving at Velocity, or hides it. */
	void Predict(bool bAirborne, const FVector& Location, const FVector& Velocity);

protected:
	virtual void BeginPlay() override;
};
