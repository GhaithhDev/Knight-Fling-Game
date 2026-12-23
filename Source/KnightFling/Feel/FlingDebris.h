// A small physics piece thrown out by a burst (dust puffs, crate splinters, coin sparkles). It tumbles,
// bounces off the ground, then shrinks away and destroys itself. SpawnBurst throws a whole burst using
// a named style from Project Settings > Knight Fling > Feel.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "FlingDebris.generated.h"

class UFlingModelComponent;
class USphereComponent;

UCLASS(NotPlaceable)
class KNIGHTFLING_API AFlingDebris : public AActor
{
	GENERATED_BODY()

public:
	AFlingDebris();

	/**
	 * Throws a burst of pieces. Scale multiplies the piece count and speed (a bigger impact, a bigger
	 * burst). Tint multiplies the pieces' own colour. Direction tilts the burst (up by default).
	 */
	static void SpawnBurst(UWorld* World, FName StyleName, const FVector& Location, const FLinearColor& Tint,
		float Scale = 1.f, const FVector& Direction = FVector::UpVector);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Launch(const FVector& Velocity, float InLifetime);

	/** The solid part; every piece bounces like a small ball whatever it looks like. */
	UPROPERTY(VisibleAnywhere, Category = "Debris")
	TObjectPtr<USphereComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Debris")
	TObjectPtr<UFlingModelComponent> Model;

	FVector BaseScale = FVector::OneVector;
	float Lifetime = 1.f;
	float Age = 0.f;

	/** Pieces alive in the game, so bursts can respect the cap. */
	static int32 LiveCount;
};
