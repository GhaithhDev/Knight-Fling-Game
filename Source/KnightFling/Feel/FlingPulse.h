// One drawn shape that flashes at a moment: the dust ring round a slam, the stroke of a sword dash. It
// grows, thins away and destroys itself. Styles come from Project Settings > Knight Fling > Feel.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Settings/FlingFeelSettings.h"

#include "FlingPulse.generated.h"

class UFlingModelComponent;

UCLASS(NotPlaceable)
class KNIGHTFLING_API AFlingPulse : public AActor
{
	GENERATED_BODY()

public:
	AFlingPulse();

	/** Shows the style called StyleName at Location, or carried along by Follow. None does nothing. */
	static void Spawn(UWorld* World, FName StyleName, const FVector& Location, AActor* Follow = nullptr);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Pulse")
	TObjectPtr<UFlingModelComponent> Model;

	FPulseStyle Style;
	float Age = 0.f;
};
