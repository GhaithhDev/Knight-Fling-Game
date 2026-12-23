// The launch gauge shown while winding up: one narrow paper bar that fills with ink, a tick where each
// lesser grade begins, and the sweet spot marked with a bracket and hatching. A red needle leads the ink.
// Grades come from Project Settings > Knight Fling > Launch, so retuning one moves its mark.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "FlingPowerMeterWidget.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UWidget;
struct FLaunchGrade;

UCLASS()
class KNIGHTFLING_API UFlingPowerMeterWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Moves the needle; Value is 0 (empty) to 1 (full). */
	void SetValue(float Value);

protected:
	virtual void NativeOnInitialized() override;

	/** The bar the marks and needle sit on. Bound by name in a Widget Blueprint subclass. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> MeterTrack;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Needle;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Fill;

private:
	void BuildDefaultLayout();
	void AddTick(float Meter);
	void AddSweetSpot(const FLaunchGrade& Grade);
};
