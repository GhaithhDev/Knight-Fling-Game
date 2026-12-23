// One thing in the map the knight can hit: a coin, shield, guard, crate, hay bale, spikes, mud, barricade or
// the demo's end. Place it in the level and pick its ObstacleId; everything about it comes from that row in
// Project Settings > Knight Fling > Obstacles: the model, the hit area, how it changes the knight, and how it
// reacts (flies off, shatters, pops, squashes). Used up in one run, it is back where it was placed for the
// next. Subclass it only for behaviour a row can't describe.
#pragma once

#include "CoreMinimal.h"
#include "Feel/FlingSpring.h"
#include "GameFramework/Actor.h"
#include "Settings/FlingObstacleSettings.h"

#include "FlingObstacle.generated.h"

class AFlingKnight;
class UFlingModelComponent;
class UCapsuleComponent;

UCLASS()
class KNIGHTFLING_API AFlingObstacle : public AActor
{
	GENERATED_BODY()

public:
	AFlingObstacle();

	/** Back to where and how it was placed, ready to be hit again. */
	virtual void ResetForRun();

	const FObstacleDefinition& GetDefinition() const { return Definition; }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	/** The obstacle's own reaction to being hit. Override for custom reactions. */
	virtual void React(const AFlingKnight& Knight);

	/** Which row of Project Settings > Knight Fling > Obstacles this is. */
	UPROPERTY(EditAnywhere, Category = "Obstacle", meta = (GetOptions = "KnightFling.FlingObstacleSettings.GetObstacleIds"))
	FName ObstacleId = TEXT("Coin");

	UPROPERTY(VisibleAnywhere, Category = "Obstacle")
	TObjectPtr<USceneComponent> Root;

	/** Lies across the lane; as wide as the row says, or a ball. */
	UPROPERTY(VisibleAnywhere, Category = "Obstacle")
	TObjectPtr<UCapsuleComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Obstacle")
	TObjectPtr<UFlingModelComponent> Model;

private:
	UFUNCTION()
	void HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Reads the row and shows its model and hit area. */
	void ApplyDefinition();

	bool CanBeHit() const;
	/** Out of the run: hidden and not hittable until ResetForRun. */
	void Vanish();
	void PlayHitFeedback();
	void StartKnockAway(const AFlingKnight& Knight);
	void TickWaiting(float DeltaSeconds);
	void TickKnockAway(float DeltaSeconds);
	void TickCollect(float DeltaSeconds);
	void TickSquash(float DeltaSeconds);

	FObstacleDefinition Definition;

	/** Where it was placed in the map. */
	FTransform PlacedTransform;

	enum class EState : uint8
	{
		Waiting,
		KnockedAway,
		Collecting,
		Done
	};
	EState State = EState::Waiting;

	float LastHitTime = -1.f;
	float StateAge = 0.f;
	FVector KnockVelocity = FVector::ZeroVector;
	FFlingSpring SquashSpring;
};
