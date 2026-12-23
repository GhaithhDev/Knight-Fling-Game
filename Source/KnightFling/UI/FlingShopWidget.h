// The workshop between runs. The catapult stays in view on the left; on the right, the player's gold, a
// dark table with a row per upgrade, a line about the row being pointed at, and a breathing Fling! button
// (or the primary key) to start the next run. Prices and purchases go through the progress subsystem; the
// shop only shows them and forwards clicks. Reads Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingShopWidget.generated.h"

class UButton;
class UFlingUpgradeRowWidget;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingShopFling);

UCLASS()
class KNIGHTFLING_API UFlingShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Open();
	void Close();

	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FOnFlingShopFling OnFling;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WalletText;

	/** Rows are added here, one per upgrade. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RowList;

	/** What the row being pointed at does, and its level. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> FlingButton;

private:
	void BuildDefaultLayout();
	void CreateRows();
	void Refresh();
	void ShowDetail(FName UpgradeId);

	UFUNCTION()
	void HandleProgressChanged();

	UFUNCTION()
	void HandleBuyRequested(FName UpgradeId);

	UFUNCTION()
	void HandleRowFocused(FName UpgradeId);

	UFUNCTION()
	void HandleFlingClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFlingUpgradeRowWidget>> Rows;

	FName DetailUpgrade;

	FWidgetTweener Tweener;
	float OpenTime = -1.f;
};
