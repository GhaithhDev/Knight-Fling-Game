// The round minimap in the corner of the flight HUD: the road he is on and the roads near it, turned so that
// ahead is always up, on ground in the zone's colour. The helmet marks the knight; the flag his best
// distance; a chest or the dragon's castle stands where a road ends; trees and rocks are the level's own.
// Reads the roads and scenery in the level, the save and the game state; Project Settings > Knight Fling > Map.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/FlingTypes.h"
#include "Road/FlingChart.h"

#include "FlingMinimapWidget.generated.h"

class AFlingGameState;
class FFlingInkPaint;

UCLASS()
class KNIGHTFLING_API UFlingMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** Something standing in the level, in world metres. */
	struct FMark
	{
		FName Picture;
		FVector2f Spot = FVector2f::ZeroVector;
		/** In pixels. */
		float Height = 0.f;
	};

	UFUNCTION()
	void HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase);

	void Survey();
	void FindScenery();
	/** Moves the view to the knight. Share is how much of the way it turns and changes colour, 0 to 1. */
	void Follow(float Share);

	FVector2f ToDial(const FVector2f& WorldMeters) const;
	void PaintRoad(FFlingInkPaint& Paint, const TArray<FVector2f>& Points) const;
	void PaintMark(FFlingInkPaint& Paint, const FMark& Mark) const;
	void PaintRim(FFlingInkPaint& Paint) const;
	AFlingGameState* GetFlingState() const;

	FFlingChart Chart;
	TArray<FMark> Scenery;
	/** Flags and what stands where the roads end; drawn over the scenery. */
	TArray<FMark> Marks;

	/** World metres, and the way he is heading. */
	FVector2f Knight = FVector2f::ZeroVector;
	FVector2f Forward = FVector2f(1.f, 0.f);
	FLinearColor Ground = FLinearColor::White;
};
