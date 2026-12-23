// The player's side of the game: turns key presses into game-mode actions, owns the screens (HUD,
// results, shop, pause) and shows the right one for each phase, and plays the fade between runs. Also has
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
	void ApplyInputMode(bool bMenuOpen);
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
	void SetPauseOpen(bool bOpen);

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

	/** True while the screen fades between runs; input waits. */
	bool bTransitioning = false;
};
