#include "UI/FlingRoadArrowsWidget.h"

#include "Settings/FlingUISettings.h"
#include "UI/FlingInkPaint.h"

namespace
{
	/** The arrows, in pixels at 1080p: width of the road and of the head, and the head's length. */
	constexpr float RoadWidth = 50.f;
	constexpr float HeadWidth = 104.f;
	constexpr float HeadLength = 56.f;
	constexpr int32 CurveSteps = 28;

	/** How long an arrow keeps going straight up at both ends before it swings across. */
	constexpr float CurveStrength = 1.9f;

	/** Height kept above the tips for the seal, price or padlock and the way's name; and below, for the helmet. */
	constexpr float TipTop = 128.f;
	constexpr float FootBottom = 66.f;

	/** The feet of neighbouring arrows stand this far apart, so all of them show at the helmet. */
	constexpr float FootGap = 34.f;

	/** The marks above the tips: their middle, from the top of the picture, and their size. */
	constexpr float MarkY = 42.f;
	constexpr float SealRadius = 34.f;

	/** Dashes painted down the middle of a road: every other stretch of this many curve steps. */
	constexpr int32 DashSteps = 2;
	constexpr float DashWidth = 6.f;

	constexpr float InkWidth = 4.f;

	TArray<FVector2f> Offset(const FVector2f& Center, std::initializer_list<FVector2f> Points)
	{
		TArray<FVector2f> Result;
		for (const FVector2f& Point : Points)
		{
			Result.Add(Center + Point);
		}
		return Result;
	}
}

void UFlingRoadArrowsWidget::Show(const TArray<FFlingRoadArrow>& InArrows)
{
	Arrows = InArrows;
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 UFlingRoadArrowsWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (Arrows.IsEmpty())
	{
		return Top;
	}
	FFlingInkPaint Paint(AllottedGeometry, OutDrawElements, Top, InWidgetStyle.GetColorAndOpacityTint().A);
	const FVector2f Size(AllottedGeometry.GetLocalSize());
	const FVector2f Helmet(Size.X * 0.5f, Size.Y - FootBottom * 0.5f);

	// Two passes, so the chosen road always lies on top of the others where they meet.
	for (const bool bChosen : { false, true })
	{
		for (int32 Index = 0; Index < Arrows.Num(); ++Index)
		{
			if (Arrows[Index].bChosen == bChosen)
			{
				const float FromMiddle = Index - (Arrows.Num() - 1) * 0.5f;
				PaintArrow(Paint, Arrows[Index], Helmet + FVector2f(FromMiddle * FootGap, -FootBottom * 0.25f), FVector2f(Size.X * (Index + 0.5f) / Arrows.Num(), TipTop));
			}
		}
	}
	PaintHelmet(Paint, Helmet);
	return Paint.GetLayer();
}

void UFlingRoadArrowsWidget::PaintArrow(FFlingInkPaint& Paint, const FFlingRoadArrow& Arrow, const FVector2f& Foot, const FVector2f& Tip) const
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const FLinearColor Ink = Arrow.bOpen ? S->InkColor : S->MutedTextColor;
	const FLinearColor Fill = !Arrow.bOpen ? S->DisabledButtonColor : Arrow.bChosen ? S->AccentColor : S->RoadArrowColor;

	const FVector2f Neck = Tip + FVector2f(0.f, HeadLength);
	const FVector2f Up(0.f, (Neck.Y - Foot.Y) * CurveStrength);
	const TArray<FVector2f> Middle = FFlingInkPaint::Curve(Foot, Up, Neck, Up, CurveSteps);
	Paint.Band(Middle, RoadWidth, Fill, Ink, InkWidth);
	Paint.Shape({ Tip, Neck + FVector2f(HeadWidth * 0.5f, 0.f), Neck - FVector2f(HeadWidth * 0.5f, 0.f) }, Fill, Ink, InkWidth);
	for (int32 Step = DashSteps * 2; Step + DashSteps < Middle.Num(); Step += DashSteps * 2)
	{
		Paint.Line({ Middle[Step], Middle[Step + DashSteps / 2], Middle[Step + DashSteps] }, S->PaperColor, DashWidth);
	}

	const FVector2f Mark(Tip.X, MarkY);
	if (!Arrow.bOpen)
	{
		PaintPadlock(Paint, Mark);
	}
	else if (Arrow.bTaken)
	{
		PaintSeal(Paint, Mark);
	}
}

void UFlingRoadArrowsWidget::PaintSeal(FFlingInkPaint& Paint, const FVector2f& Center) const
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	Paint.Shape(FFlingInkPaint::Circle(Center, SealRadius, 12, 2.f), S->AccentColor, S->InkColor, InkWidth);
	Paint.Line(Offset(Center, { FVector2f(-14.f, 1.f), FVector2f(-4.f, 12.f), FVector2f(15.f, -12.f) }), S->PaperColor, 7.f);
}

void UFlingRoadArrowsWidget::PaintPadlock(FFlingInkPaint& Paint, const FVector2f& Center) const
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	TArray<FVector2f> Shackle;
	for (int32 Step = 0; Step <= 12; ++Step)
	{
		const float Angle = PI * (1.f + Step / 12.f);
		Shackle.Add(Center + FVector2f(FMath::Cos(Angle) * 15.f, FMath::Sin(Angle) * 17.f - 8.f));
	}
	Shackle.Insert(Shackle[0] + FVector2f(0.f, 12.f), 0);
	Shackle.Add(Shackle.Last() + FVector2f(0.f, 12.f));
	Paint.Line(Shackle, S->MutedTextColor, 8.f);
	Paint.Shape(Offset(Center, { FVector2f(-26.f, -4.f), FVector2f(26.f, -4.f), FVector2f(26.f, 32.f), FVector2f(-26.f, 32.f) }), S->DisabledButtonColor, S->MutedTextColor, InkWidth);
	Paint.Shape(FFlingInkPaint::Circle(Center + FVector2f(0.f, 11.f), 5.f), S->MutedTextColor, S->MutedTextColor, 1.f);
	Paint.Line(Offset(Center, { FVector2f(0.f, 11.f), FVector2f(0.f, 23.f) }), S->MutedTextColor, 5.f);
}

void UFlingRoadArrowsWidget::PaintHelmet(FFlingInkPaint& Paint, const FVector2f& Center) const
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const TArray<FVector2f> Plume = FFlingInkPaint::Curve(Center + FVector2f(0.f, -30.f), FVector2f(-30.f, -40.f), Center + FVector2f(-58.f, -20.f), FVector2f(-20.f, 40.f), 10);
	Paint.Band(Plume, 14.f, S->AccentColor, S->InkColor, InkWidth * 0.75f);
	Paint.Shape(Offset(Center, { FVector2f(0.f, -34.f), FVector2f(20.f, -22.f), FVector2f(27.f, 2.f), FVector2f(24.f, 24.f), FVector2f(0.f, 34.f), FVector2f(-24.f, 24.f),
		FVector2f(-27.f, 2.f), FVector2f(-20.f, -22.f) }), S->SteelColor, S->InkColor, InkWidth);
	Paint.Line(Offset(Center, { FVector2f(-19.f, 0.f), FVector2f(19.f, 0.f) }), S->InkColor, 8.f);
	Paint.Line(Offset(Center, { FVector2f(0.f, 6.f), FVector2f(0.f, 30.f) }), S->InkColor, 2.5f);
}
