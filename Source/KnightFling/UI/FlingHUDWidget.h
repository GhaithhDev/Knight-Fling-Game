// The in-run HUD, keeping the middle of the screen open. Top left: gold this run on a paper plaque, punching
// when it arrives, with "+N" popups rising from what paid it. Top centre: distance and best, on another.
// Top right: the round minimap. Bottom corners while
// flying: the dash and the slam with their charges; right of centre, the combo. Upper third: the launch grade ("PERFECT!") and zone
// names popping in and out. Bottom centre: the control prompt, and the gauge while winding up. It also
// owns the fade between screens. Reads the game state each frame and listens to its events. Widgets are
// code-built unless a Widget Blueprint subclass supplies them by name (Project Settings > Knight Fling >
// UI > HUD Widget Class).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/FlingTypes.h"
#include "UI/WidgetTweener.h"

#include "FlingHUDWidget.generated.h"

class AFlingGameState;
class UCanvasPanel;
class UFlingAbilityWidget;
class UFlingComboWidget;
class UFlingMinimapWidget;
class UFlingPowerMeterWidget;
class UImage;
class UTextBlock;
struct FLaunchGrade;

UCLASS()
class KNIGHTFLING_API UFlingHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fades to ink, calls OnCovered, holds, fades back, then calls OnDone. */
	void PlayTransition(TFunction<void()> OnCovered, TFunction<void()> OnDone);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Holds the distance, gold and abilities; hidden on the results and shop screens. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RunInfo;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DistanceText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BestText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CoinText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingAbilityWidget> DashAbility;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingAbilityWidget> SlamAbility;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingComboWidget> Combo;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingMinimapWidget> Minimap;

	/** Launch grades and other big moments ("New best!"). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GradeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ZoneText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PromptText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingPowerMeterWidget> PowerMeter;

	/** Full-screen layer the "+N" popups are added to. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> PopupLayer;

	/** Full-screen ink for the transition between screens. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> FadeImage;

private:
	void BuildDefaultLayout();
	void RefreshRunInfo();
	void ShowAbilities(bool bShow);
	void ShowPrompt(const FText& Prompt);
	void HidePrompt();
	void ShowFlightHint();
	void ShowMoment(const FText& Text, const FLinearColor& Color, float FromScale);
	void SpawnCoinPopup(int32 Amount, const FVector& WorldLocation);
	/** Text that pops at a spot in the world, rises and fades. Null when that spot is off screen. */
	UTextBlock* SpawnPopup(const FText& Text, const FLinearColor& Color, const FVector& WorldLocation, const FVector2D& ScreenOffset);
	AFlingGameState* GetFlingState() const;

	UFUNCTION()
	void HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase);

	UFUNCTION()
	void HandleLaunchGraded(const FLaunchGrade& Grade);

	UFUNCTION()
	void HandleZoneEntered(int32 ZoneIndex);

	UFUNCTION()
	void HandleCoinsGained(int32 Amount, FVector WorldLocation);

	UFUNCTION()
	void HandleChargesChanged(int32 Charges, int32 MaxCharges);

	UFUNCTION()
	void HandleComboChanged(int32 Count, int32 Multiplier);

	UFUNCTION()
	void HandleSmash(FVector WorldLocation);

	UFUNCTION()
	void HandleBestPassed();

	UFUNCTION()
	void HandleJunctionFound(FName JunctionId);

	FWidgetTweener Tweener;

	/** The coin popup still taking in coins, what it adds up to, and when it closes. */
	TWeakObjectPtr<UTextBlock> OpenCoinPopup;
	int32 OpenCoinPopupTotal = 0;
	double OpenCoinPopupUntil = 0.0;

	int32 ShownDistance = INDEX_NONE;
	int32 ShownCoins = INDEX_NONE;
};
