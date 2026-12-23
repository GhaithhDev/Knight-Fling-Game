// Shows one of the game's models by name, with its ink class. The mesh carries its own colours (vertex
// colours) and materials, so nothing else is needed. Models are visual only; collision lives on the
// actors. Reads Project Settings > Knight Fling > Visuals.
#pragma once

#include "CoreMinimal.h"
#include "Art/FlingInk.h"
#include "Components/StaticMeshComponent.h"

#include "FlingModelComponent.generated.h"

UCLASS(ClassGroup = (KnightFling), meta = (BlueprintSpawnableComponent))
class KNIGHTFLING_API UFlingModelComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UFlingModelComponent();

	/** Creates, attaches and registers a model on Owner at runtime. */
	static UFlingModelComponent* Create(AActor& Owner, USceneComponent& Parent, FName ModelName, EFlingInk Ink, const FTransform& Relative = FTransform::Identity);

	/** Shows the model called ModelName. Unknown names log a warning and show nothing. */
	void SetModel(FName ModelName, EFlingInk Ink);
};
