// The combo beside the flight: how many hits in a row, what it multiplies gold by, a shout at milestones
// ("Gallant!") and a bar draining toward losing it. Pops on every hit and leaves when the combo is lost.
// The HUD feeds it. Reads Project Settings > Knight Fling > Combo and > UI.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingComboWidget.generated.h"

class UImage;
class UTextBlock;

UCLASS()
class KNIGHTFLING_API UFlingComboWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowCombo(int32 Count, int32 Multiplier);

	/** Share of the time left to land the next hit, 1 to 0. */
	void SetTimeShare(float Share);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MultiplierText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ShoutText;

	/** Shrinks from the right as time runs out. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TimeBar;

private:
	void BuildDefaultLayout();

	FWidgetTweener Tweener;
	bool bShown = false;
};
