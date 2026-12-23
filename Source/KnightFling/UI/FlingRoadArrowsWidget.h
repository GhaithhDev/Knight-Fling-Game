// The picture in the road picker: thick curved arrows fanning up from the knight's helmet, one per way out
// of a junction. The chosen way is red, the other open ones brown, closed ones grey. Above each tip: a wax
// seal on the way he takes now, a padlock on a closed one, nothing where the price goes.
// Reads Project Settings > Knight Fling > UI for its colours.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "FlingRoadArrowsWidget.generated.h"

class FFlingInkPaint;

/** How one way out of a junction is drawn. */
struct FFlingRoadArrow
{
	bool bOpen = false;
	/** The one the player is pointing at. */
	bool bChosen = false;
	/** The one the knight takes now. */
	bool bTaken = false;
};

UCLASS()
class KNIGHTFLING_API UFlingRoadArrowsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** One arrow per way, left to right. */
	void Show(const TArray<FFlingRoadArrow>& InArrows);

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void PaintArrow(FFlingInkPaint& Paint, const FFlingRoadArrow& Arrow, const FVector2f& Foot, const FVector2f& Tip) const;
	void PaintSeal(FFlingInkPaint& Paint, const FVector2f& Center) const;
	void PaintPadlock(FFlingInkPaint& Paint, const FVector2f& Center) const;
	void PaintHelmet(FFlingInkPaint& Paint, const FVector2f& Center) const;

	TArray<FFlingRoadArrow> Arrows;
};
