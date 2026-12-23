// The ring on the ground where the knight will come down if nothing gets in the way. It closes in as he
// drops, so the player can line up a guard or a hay bale and time a slam.
// Reads Project Settings > Knight Fling > Knight > Landing Marker.
#pragma once

#include "CoreMinimal.h"
#include "Art/FlingModelComponent.h"

#include "FlingLandingMarker.generated.h"

class FFlingRoute;

UCLASS()
class KNIGHTFLING_API UFlingLandingMarker : public UFlingModelComponent
{
	GENERATED_BODY()

public:
	UFlingLandingMarker();

	/** Moves the ring to the landing spot of a body at a lane position moving at a lane velocity, or hides it. */
	void Predict(bool bAirborne, const FFlingRoute& Route, const FVector& Position, const FVector& Velocity);

protected:
	virtual void BeginPlay() override;
};
