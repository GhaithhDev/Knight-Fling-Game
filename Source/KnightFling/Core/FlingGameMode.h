// Runs the game loop: aim, wind up, release, fly, land, results, shop, and back to aiming. It finds
// the run's actors in the level, turns player input into the right
// action for the current phase, and records the run in the game state. It decides; the actors and
// widgets present. Each phase's work lives in the actor that owns it (catapult, knight, track).
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingCombo.h"
#include "Core/FlingTypes.h"
#include "GameFramework/GameModeBase.h"

#include "FlingGameMode.generated.h"

class AFlingCameraRig;
class AFlingCatapult;
class AFlingEnvironment;
class AFlingGameState;
class AFlingKnight;
class AFlingObstacle;
class AFlingSoundscape;
class AFlingTrack;

UCLASS()
class KNIGHTFLING_API AFlingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFlingGameMode();

	/** Space / click / A: wind up, release or dash depending on the phase. */
	void HandlePrimaryInput();

	/** S / right click / B: slam while flying. */
	void HandleSlamInput();

	/** Aim axis, -1 to 1, while aiming. */
	void HandleAimInput(float Axis);

	/** Steer axis, -1 (left) to 1 (right), while flying. */
	void HandleSteerInput(float Axis);

	/** From the results to the shop, back at the catapult. Call it while the screen is covered. */
	void OpenShop();

	/** Resets everything for the next fling. Call it while the screen is covered. */
	void StartNewRun();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	/** What to add, with a warning, when the level has no such actor (a test level). The map places its own. */
	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingCatapult> CatapultClass;

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingKnight> KnightClass;

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingTrack> TrackClass;

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingCameraRig> CameraRigClass;

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingEnvironment> EnvironmentClass;

	UPROPERTY(EditDefaultsOnly, Category = "Classes")
	TSubclassOf<AFlingSoundscape> SoundscapeClass;

private:
	template <typename T>
	T* FindOrSpawn(TSubclassOf<T> Class);

	void FindRunActors();
	void ViewThroughCameraRig();
	void BeginCharging();
	void ReleaseCharge();
	void UpdateFlight(float DeltaSeconds);
	/** Lays the route the player picked and returns the Id of the road it ends on (None = the main road). */
	FName BuildRoute();
	void CheckBestPassed(float DistanceMeters);
	void CheckJunctions(float Distance);
	void ShowCombo();
	void AddToCombo(const FVector& Location);
	void EndRun(ERunEndReason Reason);
	void ShowResults(int32 ForRun);
	AFlingGameState* GetFlingState() const;
	EFlingPhase GetPhase() const;

	UFUNCTION()
	void HandleArmReleased();

	UFUNCTION()
	void HandleObstacleHit(AFlingObstacle* Obstacle, bool bSmash);

	UFUNCTION()
	void HandleChargesChanged(int32 Charges);

	UPROPERTY(Transient)
	TObjectPtr<AFlingCatapult> Catapult;

	UPROPERTY(Transient)
	TObjectPtr<AFlingKnight> Knight;

	UPROPERTY(Transient)
	TObjectPtr<AFlingTrack> Track;

	UPROPERTY(Transient)
	TObjectPtr<AFlingCameraRig> CameraRig;

	/** Locked in at release; used when the arm lets go. */
	float ReleasedMeter = 0.f;
	float ReleasedSpeedMultiplier = 1.f;
	FVector ReleasedDirection = FVector::ForwardVector;

	FFlingCombo Combo;

	/** The best distance before this run; 0 once passed, or when there is none to beat. */
	float BestToPassMeters = 0.f;

	/** Counts runs, so a delayed step from an old run never touches the new one. */
	int32 RunSerial = 0;
	FTimerHandle ResultsTimer;
};
