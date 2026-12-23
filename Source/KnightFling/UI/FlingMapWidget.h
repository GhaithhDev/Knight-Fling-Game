// The parchment: the whole castle as the player knows it so far. Roads wind over painted country, the way he
// takes now has red dashes, a flag marks the best distance on each road, a chest the end of each side road,
// and the knight's helmet bobs where he is or last landed. Clouds drift over what nobody has reached.
// Fits itself into the space it is given. Reads the roads in the level, the save and the game state;
// Project Settings > Knight Fling > Map and UI.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/FlingMapSheet.h"

#include "FlingMapWidget.generated.h"

class FFlingInkPaint;
class UFlingArtSubsystem;

UCLASS()
class KNIGHTFLING_API UFlingMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Draws the map again as things stand now. Call it when the map opens. */
	void Refresh();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void PaintRoads(FFlingInkPaint& Paint) const;
	void PaintClouds(FFlingInkPaint& Paint, UFlingArtSubsystem& Art) const;
	void PaintKnight(FFlingInkPaint& Paint, UFlingArtSubsystem& Art) const;

	FFlingMapSheet Sheet;
	FVector2f Knight = FVector2f::ZeroVector;
	float Seconds = 0.f;
};
