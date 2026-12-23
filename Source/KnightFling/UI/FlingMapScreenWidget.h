// The map screen: the parchment over the darkened game with a Close button on its lower roller. Opened with a
// key, from the workshop or from the pause screen; the player controller opens and closes it.
// Reads Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "UI/FlingMenuWidget.h"
#include "UI/WidgetTweener.h"

#include "FlingMapScreenWidget.generated.h"

class UButton;
class UFlingMapWidget;

UCLASS()
class KNIGHTFLING_API UFlingMapScreenWidget : public UFlingMenuWidget
{
	GENERATED_BODY()

public:
	void Open();
	void Close();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UFlingMapWidget> Map;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> CloseButton;

private:
	void BuildDefaultLayout();

	FWidgetTweener Tweener;
};
