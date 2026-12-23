// The player's side of the game: turns key presses into game-mode actions, owns the screens (HUD,
// results, shop, pause, map) and shows the right one for each phase, and plays the fade between runs. Also has
// dev console commands: FlingResetProgress, FlingAddCoins <n>.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingInputBuilder.h"
#include "Core/FlingTypes.h"
#include "GameFramework/PlayerController.h"

#include "FlingPlayerController.generated.h"

class AFlingGameMode;
class AFlingGameState;
class UFlingHUDWidget;
class UFlingMapScreenWidget;
class UFlingPauseWidget;
class UFlingResultsWidget;
class UFlingShopWidget;
struct FInputActionValue;

UCLASS()
class KNIGHTFLING_API AFlingPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Dev: wipe the save. */
	UFUNCTION(Exec)
	void FlingResetProgress();

	/** Dev: add coins to the save. */
	UFUNCTION(Exec)
	void FlingAddCoins(int32 Amount);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void CreateScreens();
	/** Pauses the run while a screen lies over it, and frees the mouse while there is something to click. */
	void ApplyScreens();
	bool IsBetweenRuns() const;
	void StartNextRun();

	/** Fades out, runs a game mode step while covered (if still in FromPhase), and fades back in. */
	void CoverAndDo(EFlingPhase FromPhase, void (AFlingGameMode::*Step)());
	AFlingGameMode* GetFlingMode() const;
	AFlingGameState* GetFlingState() const;

	void HandlePrimary(const FInputActionValue& Value);
	void HandleSlam(const FInputActionValue& Value);
	void HandleAim(const FInputActionValue& Value);
	void HandleSteer(const FInputActionValue& Value);
	void HandleMusic(const FInputActionValue& Value);
	void HandlePause(const FInputActionValue& Value);
	void HandleMap(const FInputActionValue& Value);
	void SetPauseOpen(bool bOpen);
	void SetMapOpen(bool bOpen);

	UFUNCTION()
	void HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase);

	UFUNCTION()
	void HandleResultsContinue();

	UFUNCTION()
	void HandleShopFling();

	UFUNCTION()
	void HandleResume();

	UFUNCTION()
	void HandleQuit();

	UFUNCTION()
	void ToggleMap();

	UPROPERTY(Transient)
	FFlingInputActions InputActions;

	UPROPERTY(Transient)
	TObjectPtr<UFlingHUDWidget> HUD;

	UPROPERTY(Transient)
	TObjectPtr<UFlingResultsWidget> Results;

	UPROPERTY(Transient)
	TObjectPtr<UFlingShopWidget> Shop;

	UPROPERTY(Transient)
	TObjectPtr<UFlingPauseWidget> PauseScreen;

	UPROPERTY(Transient)
	TObjectPtr<UFlingMapScreenWidget> MapScreen;

	bool bPauseOpen = false;
	bool bMapOpen = false;

	/** True while the screen fades between runs; input waits. */
	bool bTransitioning = false;
};
