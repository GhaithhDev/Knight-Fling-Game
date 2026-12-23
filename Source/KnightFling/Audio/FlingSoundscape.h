// Everything that plays continuously: the music (a tune, plus drums that join while the knight flies) and
// the wind that swells with his speed. Follows the phase in the game state
// and the player's music and sound switches.
// Reads Project Settings > Knight Fling > Audio.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "FlingSoundscape.generated.h"

class UAudioComponent;
class USoundBase;

UCLASS()
class KNIGHTFLING_API AFlingSoundscape : public AActor
{
	GENERATED_BODY()

public:
	AFlingSoundscape();

	/** The speed the wind follows, in cm/s. */
	void SetWindSource(const AActor* Source) { WindSource = Source; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** One loop and the volume it is easing to. */
	struct FLayer
	{
		UAudioComponent* Player = nullptr;
		float Volume = 0.f;
	};

	UAudioComponent* CreateLoop(const TCHAR* Name);
	static void StartLoop(FLayer& Layer, UAudioComponent* Player, const TSoftObjectPtr<USoundBase>& Sound);
	static void Ease(FLayer& Layer, float Target, float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Soundscape")
	TObjectPtr<UAudioComponent> TunePlayer;

	UPROPERTY(VisibleAnywhere, Category = "Soundscape")
	TObjectPtr<UAudioComponent> DrumsPlayer;

	UPROPERTY(VisibleAnywhere, Category = "Soundscape")
	TObjectPtr<UAudioComponent> WindPlayer;

	FLayer Tune;
	FLayer Drums;
	FLayer Wind;
	TWeakObjectPtr<const AActor> WindSource;
};
