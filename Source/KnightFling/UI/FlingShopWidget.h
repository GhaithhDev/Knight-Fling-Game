// The workshop between runs. The catapult stays in view on the left; on the right, the player's gold, a
// dark table with a row per upgrade, a line about the row being pointed at, and a breathing Fling! button
// (or the primary key) to start the next run. Once a junction has been reached, a second page picks the road
// to take (UFlingRoadPickerWidget); the workshop opens on it when the last run gave a reason to choose. A Map
// button opens the map. Prices and purchases go through the progress subsystem; the shop only shows them and
// forwards clicks. Reads Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "UI/FlingMenuWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingShopWidget.generated.h"

class UButton;
class UFlingRoadPickerWidget;
class UFlingUpgradeRowWidget;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingShopFling);

UCLASS()
class KNIGHTFLING_API UFlingShopWidget : public UFlingMenuWidget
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
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WalletText;

	/** Holds the two page buttons; hidden until there is a road to choose. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Tabs;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> UpgradesTab;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RoadsTab;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MapButton;

	/** The first page, and what the second is added to. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> UpgradesPage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RoadsPage;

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
	void CreateRoadPicker();
	/** Opens on the page the last run gave a reason to look at. */
	void OpenFirstPage();
	void ShowPage(bool bRoads);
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

	UFUNCTION()
	void HandleUpgradesTab();

	UFUNCTION()
	void HandleRoadsTab();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFlingUpgradeRowWidget>> Rows;

	UPROPERTY(Transient)
	TObjectPtr<UFlingRoadPickerWidget> RoadPicker;

	FName DetailUpgrade;

	FWidgetTweener Tweener;
	float OpenTime = -1.f;
};
