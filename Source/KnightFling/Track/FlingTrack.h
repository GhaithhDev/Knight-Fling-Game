// The castle track placed in the level. Owns the solid ground (one flat slab kept under the knight and tipped
// with the road, so bends and slopes have no seams to trip on), tells landings what colour their dust is,
// shows a gold flag at the player's best distance, and puts every obstacle in the level back for a new
// run. The castle itself (scenery, landmarks, signs, obstacles) is made of actors standing in the map.
// Distances are measured along the run's route from the catapult. Reads Project Settings > Knight Fling > Track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Track/FlingSurface.h"

#include "FlingTrack.generated.h"

class UBoxComponent;
class UFlingModelComponent;
class UTextRenderComponent;
struct FFlingRoadPoint;

UCLASS()
class KNIGHTFLING_API AFlingTrack : public AActor, public IFlingSurface
{
	GENERATED_BODY()

public:
	AFlingTrack();

	/** Puts back everything the last run broke, collected or knocked away. */
	void ResetForRun();

	/** Lays the solid ground along the road at Point. Call it every frame of a flight with the road under the knight. */
	void CarryGround(const FFlingRoadPoint& Point);

	/** Moves the best-distance flag along the route. 0 or less hides it. */
	void SetBestMarker(float Meters);

	virtual FLinearColor GetSurfaceColor(const FVector& Location) const override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UBoxComponent> Ground;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<USceneComponent> BestMarker;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UFlingModelComponent> BestMarkerModel;

	UPROPERTY(VisibleAnywhere, Category = "Track")
	TObjectPtr<UTextRenderComponent> BestMarkerText;
};
