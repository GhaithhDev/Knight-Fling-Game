// A fork in the road. Place it on the road it splits; side roads name it as their start. Flying past it for
// the first time unlocks it, and from then on the player picks a way in the workshop. A big signpost on the
// island between the roads points the way he will go this run, and a barrier closes each of the others.
// Reads Project Settings > Knight Fling > Roads.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Road/FlingTurn.h"

#include "FlingJunction.generated.h"

class AFlingRoad;
class UFlingModelComponent;

UCLASS()
class KNIGHTFLING_API AFlingJunction : public AActor
{
	GENERATED_BODY()

public:
	AFlingJunction();

	FName GetJunctionId() const { return JunctionId; }
	const FText& GetDisplayName() const { return DisplayName; }

	/** The road it splits. */
	AFlingRoad* GetRoad() const { return Road; }

	/** Which way that road goes on from here. */
	EFlingTurn GetRoadTurn() const { return RoadTurn; }

	/** Where it stands on its road, in cm from the road's start. */
	float GetDistance() const;

	/** Turns the sign toward Picked and closes the other ways. */
	void ShowPick(EFlingTurn Picked);

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	/** Unique and never changed: saves remember picks by it. */
	UPROPERTY(EditAnywhere, Category = "Junction")
	FName JunctionId = TEXT("Fork");

	/** Shown in the workshop. */
	UPROPERTY(EditAnywhere, Category = "Junction")
	FText DisplayName;

	UPROPERTY(EditInstanceOnly, Category = "Junction")
	TObjectPtr<AFlingRoad> Road;

	UPROPERTY(EditAnywhere, Category = "Junction")
	EFlingTurn RoadTurn = EFlingTurn::Forward;

	/** The signpost. Move it onto the island between the roads. */
	UPROPERTY(VisibleAnywhere, Category = "Junction")
	TObjectPtr<UFlingModelComponent> Sign;

private:
	void AddBarrier(const AFlingRoad& Way, float From, const AFlingRoad& Other, float OtherFrom);

	/** The boards that close the ways not taken. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UFlingModelComponent>> Barriers;
};
