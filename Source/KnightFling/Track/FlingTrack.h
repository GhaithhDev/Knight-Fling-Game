// The castle track placed in the level. Owns the solid ground, tells landings what colour their dust is,
// shows a gold flag at the player's best distance, and puts every obstacle in the level back for a new
// run. The castle itself (scenery, landmarks, signs, obstacles) is made of actors standing in the map.
// Distances are measured from the catapult at X = 0. Reads Project Settings > Knight Fling > Track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Track/FlingSurface.h"

#include "FlingTrack.generated.h"

class UBoxComponent;
class UFlingModelComponent;
class UTextRenderComponent;

UCLASS()
class KNIGHTFLING_API AFlingTrack : public AActor, public IFlingSurface
{
	GENERATED_BODY()

public:
	AFlingTrack();

	/** Puts back everything the last run broke, collected or knocked away. */
	void ResetForRun();

	/** Moves the best-distance flag. 0 or less hides it. */
	void SetBestMarker(float Meters);

	virtual FLinearColor GetSurfaceColor(const FVector& Location) const override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	void LayGround();

	/** One long slab, so nothing the knight slides over has a seam to catch on. */
	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UBoxComponent> Ground;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<USceneComponent> BestMarker;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UFlingModelComponent> BestMarkerModel;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UTextRenderComponent> BestMarkerText;
};
