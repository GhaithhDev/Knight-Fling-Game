// One upgrade in the workshop's table: its name, what it does now and after the next level ("23 to 26.5
// m/s"), and its price (dimmed when the player can't afford it, MAX when maxed). The whole row is the buy
// button. Pointing at it lights up the next value and tells the shop to show its details; buying punches
// it. The shop creates one per upgrade in Project Settings > Knight Fling > Progress.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Settings/FlingProgressSettings.h"
#include "UI/WidgetTweener.h"

#include "FlingUpgradeRowWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUpgradeRowEvent, FName, UpgradeId);

UCLASS()
class KNIGHTFLING_API UFlingUpgradeRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Share of the table's width given to each column: name, effect, cost. Used by the table's header too. */
	static constexpr float ColumnShares[3] = { 0.40f, 0.42f, 0.18f };

	void Setup(const FFlingUpgradeDefinition& InUpgrade);

	/** Shows the effect at Level (and the next) and the price. Cost is INDEX_NONE when maxed. */
	void Refresh(int32 Level, int32 Cost, bool bAffordable);

	/** The purchase landed: punch the row. */
	void PlayBought();

	const FFlingUpgradeDefinition& GetUpgrade() const { return Upgrade; }

	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FOnUpgradeRowEvent OnBuyRequested;

	/** The player pointed at this row. */
	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FOnUpgradeRowEvent OnFocused;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> BuyButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NextText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText;

private:
	void BuildDefaultLayout();
	void ShowFocus(bool bFocused);

	UFUNCTION()
	void HandleClicked();

	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	FFlingUpgradeDefinition Upgrade;
	FWidgetTweener Tweener;
};
