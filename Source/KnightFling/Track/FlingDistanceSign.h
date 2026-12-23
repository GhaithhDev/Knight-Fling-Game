// A roadside sign showing how far along the road from the catapult it stands. Drag it along any road in the level and its
// number follows. Reads Project Settings > Knight Fling > Track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "FlingDistanceSign.generated.h"

class UFlingModelComponent;
class UTextRenderComponent;

UCLASS()
class KNIGHTFLING_API AFlingDistanceSign : public AActor
{
	GENERATED_BODY()

public:
	AFlingDistanceSign();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

private:
	void ShowDistance();

	UPROPERTY(VisibleAnywhere, Category = "Sign")
	TObjectPtr<UFlingModelComponent> Model;

	UPROPERTY(VisibleAnywhere, Category = "Sign")
	TObjectPtr<UTextRenderComponent> Text;
};
