#include "UI/FlingMapWidget.h"

#include "Art/FlingArtSubsystem.h"
#include "Core/FlingGameState.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingMapSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingInkPaint.h"

namespace
{
	/** Ink round the roads, and the strokes down their middle, in pixels of the parchment. */
	constexpr float RoadInk = 5.f;
	constexpr float DashLength = 17.f;
	constexpr float DashGap = 15.f;
	constexpr float DashWidth = 5.f;
	constexpr float WayWidth = 8.f;
}

void UFlingMapWidget::Refresh()
{
	const UWorld& World = *GetWorld();
	Sheet = FFlingMapSheet(FFlingChart::Survey(World));
	if (const AFlingGameState* State = World.GetGameState<AFlingGameState>())
	{
		const FVector Spot = World.GetSubsystem<UFlingRoadSubsystem>()->GetRoute().GetPoint(State->GetLanePosition().X).Location;
		Knight = Sheet.ToSheet(FVector2f(Spot.X, Spot.Y) / FlingUnits::CmPerMeter);
	}
}

void UFlingMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Seconds += InDeltaTime;
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 UFlingMapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	UFlingArtSubsystem* Art = GetWorld()->GetSubsystem<UFlingArtSubsystem>();
	const FVector2f Paper(S->PaperSize);
	const FVector2f Space(AllottedGeometry.GetLocalSize());
	const float Scale = FMath::Min(Space.X / Paper.X, Space.Y / Paper.Y);
	if (!Art || Scale <= 0.f)
	{
		return Top;
	}

	// From here on everything is in the parchment's own pixels.
	const FGeometry PaperGeometry = AllottedGeometry.MakeChild(Paper, FSlateLayoutTransform(Scale, (Space - Paper * Scale) * 0.5f));
	FFlingInkPaint Paint(PaperGeometry, OutDrawElements, Top, InWidgetStyle.GetColorAndOpacityTint().A);
	Paint.Picture(Art->GetPicture(S->PaperPicture), FVector2f(Paper.X * 0.5f, Paper.Y), Paper.Y);
	PaintRoads(Paint);
	for (const FFlingSheetPicture& Picture : Sheet.Pictures)
	{
		Paint.Picture(Art->GetPicture(Picture.Picture), Picture.Foot, Picture.Height);
	}
	PaintClouds(Paint, *Art);
	for (const FFlingSheetPicture& Flag : Sheet.Flags)
	{
		Paint.Picture(Art->GetPicture(Flag.Picture), Flag.Foot, Flag.Height);
	}
	for (const FFlingSheetLabel& Label : Sheet.Labels)
	{
		Paint.Label(Label.Text, Label.Center, GetDefault<UFlingMapSettings>()->LabelFontSize);
	}
	PaintKnight(Paint, *Art);
	return Paint.GetLayer();
}

void UFlingMapWidget::PaintRoads(FFlingInkPaint& Paint) const
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const UFlingUISettings* UI = GetDefault<UFlingUISettings>();
	for (const FFlingSheetRoad& Road : Sheet.Roads)
	{
		if (Road.Line.Num() > 1)
		{
			Paint.Band(Road.Line, Road.bMain ? S->MainRoadWidth : S->SideRoadWidth, Road.bMain ? S->MainRoadColor : S->SideRoadColor, UI->InkColor, RoadInk);
		}
	}
	for (const FFlingSheetRoad& Road : Sheet.Roads)
	{
		if (Road.bMain)
		{
			Paint.Dashes(Road.Line, UI->PaperColor, DashWidth, DashLength, DashGap);
		}
	}
	Paint.Dashes(Sheet.Way, UI->AccentColor, WayWidth, DashLength, DashGap);
}

void UFlingMapWidget::PaintClouds(FFlingInkPaint& Paint, UFlingArtSubsystem& Art) const
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	for (int32 Index = 0; Index < Sheet.Clouds.Num(); ++Index)
	{
		// Each a little out of step with its neighbour.
		const float Angle = 2.f * PI * (Seconds / FMath::Max(S->CloudDriftSeconds, 0.1f) + Index * 0.37f);
		const FFlingSheetPicture& Cloud = Sheet.Clouds[Index];
		Paint.Picture(Art.GetPicture(Cloud.Picture), Cloud.Foot + FVector2f(FMath::Sin(Angle) * S->CloudDrift, 0.f), Cloud.Height);
	}
}

void UFlingMapWidget::PaintKnight(FFlingInkPaint& Paint, UFlingArtSubsystem& Art) const
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const float Bob = FMath::Abs(FMath::Sin(PI * Seconds / FMath::Max(S->HelmetBobSeconds, 0.1f))) * S->HelmetBob;
	Paint.Picture(Art.GetPicture(TEXT("Helmet")), Knight + FVector2f(0.f, S->HelmetHeight * 0.3f - Bob), S->HelmetHeight);
}
