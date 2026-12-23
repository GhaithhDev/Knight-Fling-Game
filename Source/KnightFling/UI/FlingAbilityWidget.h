// One ability in a bottom corner of the HUD: its key and name, then a diamond per charge, filled while
// it is still there and empty once used. The dash and the slam share one pool, so both show the same.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingAbilityWidget.generated.h"

class UHorizontalBox;
class UTextBlock;

UCLASS()
class KNIGHTFLING_API UFlingAbilityWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetLabel(const FText& Label);

	/** Redraws the diamonds; spending one punches them. */
	void SetCharges(int32 Charges, int32 MaxCharges);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> Diamonds;

private:
	void BuildDefaultLayout();

	FWidgetTweener Tweener;
	int32 ShownCharges = 0;
};
