// "Choose Path" in the workshop: the ways out of a junction the knight has reached. Point at one, then
// Confirm; he turns off there by himself from the next fling on. Shows what each way costs and which one he
// takes now. With several junctions found, a button goes round them. Prices and picks go through the
// progress subsystem; the roads come from the map through the road subsystem.
// Reads Project Settings > Knight Fling > UI and Roads.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Road/FlingTurn.h"
#include "UI/WidgetTweener.h"

#include "FlingRoadPickerWidget.generated.h"

class AFlingJunction;
class UButton;
class UFlingRoadArrowsWidget;
class UTextBlock;

UCLASS()
class KNIGHTFLING_API UFlingRoadPickerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows a junction with its current way chosen. None shows the last one found along the roads. */
	void Open(FName JunctionId);

	/** Reads prices and picks again, keeping what the player is pointing at. */
	void Refresh();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> JunctionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingRoadArrowsWidget> ArrowPicture;

	/** What the chosen way is. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DetailText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ConfirmButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextJunctionButton;

private:
	/** One way out of the junction being shown. */
	struct FWay
	{
		EFlingTurn Turn = EFlingTurn::Forward;
		/** False when no road leaves this way. */
		bool bOpen = false;
		/** What a pick saves: the side road's Id, or None for the junction's own road. */
		FName RoadId;
		FText RoadName;
	};

	void BuildDefaultLayout();
	void ShowJunction(AFlingJunction& Junction);
	TArray<AFlingJunction*> FindUnlockedJunctions() const;
	void Choose(EFlingTurn Turn);
	const FWay* FindChosen() const;

	UFUNCTION()
	void HandleLeft() { Choose(EFlingTurn::Left); }

	UFUNCTION()
	void HandleForward() { Choose(EFlingTurn::Forward); }

	UFUNCTION()
	void HandleRight() { Choose(EFlingTurn::Right); }

	UFUNCTION()
	void HandleConfirm();

	UFUNCTION()
	void HandleNextJunction();

	/** Price and name above each arrow, in the order of Ways. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CostTexts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> NameTexts;

	/** Left, forward, right. */
	TArray<FWay> Ways;
	FName JunctionId;
	EFlingTurn Chosen = EFlingTurn::Forward;
	FWidgetTweener Tweener;
};
