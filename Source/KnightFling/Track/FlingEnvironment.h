// The air around the castle: the sun, the painted sky, the backdrop on the horizon and the ink-and-cel
// post-process that gives the whole game its drawn look. It travels with the camera and blends each
// zone's mood (tint, haze, sky colours, backdrop) into the next. It works in the editor's viewport too, so
// the map looks there as it does in the game.
// Reads Project Settings > Knight Fling > Visuals, and the zones in Track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Settings/FlingVisualSettings.h"

#include "FlingEnvironment.generated.h"

class AFlingRoad;
class UDirectionalLightComponent;
class UFlingModelComponent;
class UPostProcessComponent;
class UStaticMeshComponent;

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

	/** Where the camera is, in the game or in the editor's viewport. False when nothing is looking. */
	bool FindView(FVector& OutLocation) const;

	/** The road the camera is over and how far along it, in cm: on the run's route in the game, the nearest in the editor. */
	const AFlingRoad* FindRoad(const FVector& View, float& OutAlongRoad) const;

	/** Moves with the camera, so the horizon never comes closer, and shows the mood there. */
	void FollowView();

	/** A mood on its way into the next, and how much of each backdrop shows (0 to 1). */
	struct FMix
	{
		FZoneMood Mood;
		TMap<FName, float> Backdrops;
	};

	/** Mixes the moods around a distance along a road, in cm. A side road starts in the mood of its junction. */
	FMix MixMoods(const AFlingRoad* Road, float AlongRoad) const;
	void ApplyMood(const AFlingRoad* Road, float AlongRoad);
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
