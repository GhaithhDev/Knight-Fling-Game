// The air around the castle: the sun, the painted sky, the backdrop on the horizon and the ink-and-cel
// post-process that gives the whole game its drawn look. It travels with the camera and blends each
// zone's mood (tint, haze, sky colours, backdrop) into the next. It works in the editor's viewport too, so
// the map looks there as it does in the game.
// Reads Project Settings > Knight Fling > Visuals, and the zones in Track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "FlingEnvironment.generated.h"

class UDirectionalLightComponent;
class UFlingModelComponent;
class UPostProcessComponent;
class UStaticMeshComponent;
struct FZoneMood;

UCLASS()
class KNIGHTFLING_API AFlingEnvironment : public AActor
{
	GENERATED_BODY()

public:
	AFlingEnvironment();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
	virtual void PostRegisterAllComponents() override;
	virtual void Destroyed() override;
#endif

protected:
	virtual void BeginPlay() override;

private:
#if WITH_EDITOR
	/** Actors don't tick in the editor's viewport unless it is set to realtime; the editor's own frame always comes. */
	void FollowEditorView(UWorld* World, ELevelTick TickType, float DeltaSeconds);

	FDelegateHandle EditorFrame;
#endif

	void SetUp();
	void SetUpSun();
	void SetUpSky();
	void SetUpBackdrops();
	void SetUpInk();

	/** The camera's X, in the game or in the editor's viewport. False when nothing is looking. */
	bool FindViewX(float& OutX) const;

	/** Moves with the camera, so the horizon never comes closer, and shows the mood there. */
	void FollowView();

	/** Mixes the moods around Meters and applies the result. */
	void ApplyMood(float Meters);
	void WriteColors(const FZoneMood& Mood);

	UPROPERTY(VisibleAnywhere, Category = "Environment")
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere, Category = "Environment")
	TObjectPtr<UStaticMeshComponent> Sky;

	UPROPERTY(VisibleAnywhere, Category = "Environment")
	TObjectPtr<UPostProcessComponent> Ink;

	/** One per backdrop model the moods use. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UFlingModelComponent>> Backdrops;
};
