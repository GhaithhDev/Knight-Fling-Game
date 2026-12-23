// Something the knight can land on that tells impacts what colour its dust should be.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "FlingSurface.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UFlingSurface : public UInterface
{
	GENERATED_BODY()
};

class KNIGHTFLING_API IFlingSurface
{
	GENERATED_BODY()

public:
	/** Dust colour where the knight touched it. */
	virtual FLinearColor GetSurfaceColor(const FVector& Location) const = 0;
};
