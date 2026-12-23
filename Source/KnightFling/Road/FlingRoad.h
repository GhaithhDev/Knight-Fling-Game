// A road through the castle, drawn as a curve in the level: drag its points to bend it and to make it climb
// or drop. The knight, the camera and the ground all follow it. The main road starts at the catapult; a side
// road starts at a junction, turning off left or right (or carrying straight on where the main road turns).
// A side road also draws itself: the road bed on its grassy bank, and a battlemented wall on each side, bent
// along the curve. The main road leaves that off (the castle's scenery already has a road).
// Reads Project Settings > Knight Fling > Roads.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Road/FlingRoute.h"
#include "Road/FlingTurn.h"

#include "FlingRoad.generated.h"

class AFlingJunction;
class USplineComponent;
class USplineMeshComponent;

UCLASS()
class KNIGHTFLING_API AFlingRoad : public AActor
{
	GENERATED_BODY()

public:
	AFlingRoad();

	/** What saves and settings call this road. */
	FName GetRoadId() const { return RoadId; }
	const FText& GetDisplayName() const { return DisplayName; }

	/** Where it turns off another road. Null for the main road. */
	AFlingJunction* GetStart() const { return Start; }
	EFlingTurn GetTurn() const { return Turn; }
	bool IsMainRoad() const { return Start == nullptr; }

	/** Length of the curve, in cm. */
	float GetLength() const;

	/** The road at a distance from its start, in cm. Runs on straight past both ends. */
	FFlingRoadPoint GetPoint(float Distance) const;

	/** Distance along the road of the spot nearest to Location, in cm. */
	float FindDistance(const FVector& Location) const;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	/** Unique and never changed: saves remember picks and records by it. */
	UPROPERTY(EditAnywhere, Category = "Road")
	FName RoadId = TEXT("Main");

	/** Shown to the player. */
	UPROPERTY(EditAnywhere, Category = "Road")
	FText DisplayName;

	/** The junction this road starts at. Leave empty for the main road only. */
	UPROPERTY(EditInstanceOnly, Category = "Road")
	TObjectPtr<AFlingJunction> Start;

	/** Which way it leaves that junction, as the player sees it. */
	UPROPERTY(EditAnywhere, Category = "Road")
	EFlingTurn Turn = EFlingTurn::Left;

	/** Draws the road bed and walls along the curve. */
	UPROPERTY(EditAnywhere, Category = "Look")
	bool bDrawRoad = true;

	/** Where each wall begins, in metres from the road's start, so it doesn't cross the road it leaves. */
	UPROPERTY(EditAnywhere, Category = "Look", meta = (EditCondition = "bDrawRoad"))
	float LeftWallStartMeters = 0.f;

	UPROPERTY(EditAnywhere, Category = "Look", meta = (EditCondition = "bDrawRoad"))
	float RightWallStartMeters = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Road")
	TObjectPtr<USplineComponent> Curve;

private:
	void DrawRoad();
	/** Bends copies of a model along the road, from From (cm) to its end. */
	void DrawAlong(FName Model, float PieceLength, float From);

	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineMeshComponent>> Pieces;
};
