#include "UI/FlingPowerMeterWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Settings/FlingLaunchSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Size of the bar, in pixels at 1080p. */
	const FVector2D MeterSize(560.f, 18.f);

	/** The needle: width, and how far it pokes above and below the bar, in pixels. */
	constexpr float NeedleWidth = 7.f;
	constexpr float NeedleOverhang = 7.f;

	/** The bracket over the sweet spot: its height above the bar, the length of its ends and its line, in pixels. */
	constexpr float BracketRise = 15.f;
	constexpr float BracketEnd = 9.f;
	constexpr float InkLine = 2.5f;

	/** Hatching: gap between strokes in pixels, and their slant in degrees. */
	constexpr float HatchGap = 8.f;
	constexpr float HatchSlant = 24.f;
}

void UFlingPowerMeterWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	SetValue(0.f);
}

void UFlingPowerMeterWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(MeterSize.X);
	Size->SetHeightOverride(MeterSize.Y);
	WidgetTree->RootWidget = Size;

	MeterTrack = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Size->AddChild(MeterTrack);
	FlingUIStyle::Stretch(*MeterTrack, *FlingUIStyle::MakeBox(*WidgetTree, S->PaperColor, S->OutlineWidth), FAnchors(0.f, 0.f, 1.f, 1.f));

	Fill = FlingUIStyle::MakeBox(*WidgetTree, S->MutedTextColor);
	MeterTrack->AddChildToCanvas(Fill);

	// The first grade is the best one: the sweet spot.
	const TArray<FLaunchGrade>& Grades = GetDefault<UFlingLaunchSettings>()->Grades;
	for (int32 Index = 0; Index < Grades.Num(); ++Index)
	{
		if (!Grades[Index].bShowOnMeter)
		{
			continue;
		}
		if (Index == 0)
		{
			AddSweetSpot(Grades[Index]);
		}
		else
		{
			AddTick(Grades[Index].MinMeter);
		}
	}

	Needle = FlingUIStyle::MakeBox(*WidgetTree, S->AccentColor, 1.5f);
	MeterTrack->AddChildToCanvas(Needle);
}

void UFlingPowerMeterWidget::AddTick(float Meter)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	FlingUIStyle::Stretch(*MeterTrack, *FlingUIStyle::MakeBox(*WidgetTree, S->InkColor), FAnchors(Meter, 0.f, Meter, 1.f), FMargin(-InkLine * 0.5f, 0.f, InkLine, 0.f));
}

void UFlingPowerMeterWidget::AddSweetSpot(const FLaunchGrade& Grade)
{
	const FLinearColor& Ink = GetDefault<UFlingUISettings>()->InkColor;

	UCanvasPanel* Hatching = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Hatching->SetClipping(EWidgetClipping::ClipToBounds);
	FlingUIStyle::Stretch(*MeterTrack, *Hatching, FAnchors(Grade.MinMeter, 0.f, Grade.MaxMeter, 1.f));
	const float Width = (Grade.MaxMeter - Grade.MinMeter) * MeterSize.X;
	FlingUIStyle::Stretch(*Hatching, *FlingUIStyle::MakeBox(*WidgetTree, GetDefault<UFlingUISettings>()->GoldOnDarkColor, InkLine), FAnchors(0.f, 0.f, 1.f, 1.f));
	for (float X = 0.f; X < Width; X += HatchGap)
	{
		UImage* Stroke = FlingUIStyle::MakeBox(*WidgetTree, Ink);
		Stroke->SetRenderTransformAngle(HatchSlant);
		// Longer than the bar is tall, so the slanted ends are clipped off.
		FlingUIStyle::Stretch(*Hatching, *Stroke, FAnchors(0.f, 0.f, 0.f, 1.f), FMargin(X, -4.f, InkLine, -4.f));
	}

	const FAnchors Above(Grade.MinMeter, 0.f, Grade.MaxMeter, 0.f);
	FlingUIStyle::Stretch(*MeterTrack, *FlingUIStyle::MakeBox(*WidgetTree, Ink), Above, FMargin(0.f, -BracketRise, 0.f, InkLine));
	for (const float End : { Grade.MinMeter, Grade.MaxMeter })
	{
		const float Inset = End == Grade.MinMeter ? 0.f : -InkLine;
		FlingUIStyle::Stretch(*MeterTrack, *FlingUIStyle::MakeBox(*WidgetTree, Ink), FAnchors(End, 0.f, End, 0.f), FMargin(Inset, -BracketRise, InkLine, BracketEnd));
	}
}

void UFlingPowerMeterWidget::SetValue(float Value)
{
	const float X = FMath::Clamp(Value, 0.f, 1.f);
	if (UCanvasPanelSlot* FillSlot = Fill ? Cast<UCanvasPanelSlot>(Fill->Slot) : nullptr)
	{
		const float Line = GetDefault<UFlingUISettings>()->OutlineWidth;
		FillSlot->SetAnchors(FAnchors(0.f, 0.f, X, 1.f));
		FillSlot->SetOffsets(FMargin(Line, Line, 0.f, Line));
	}
	if (UCanvasPanelSlot* NeedleSlot = Needle ? Cast<UCanvasPanelSlot>(Needle->Slot) : nullptr)
	{
		// A point anchor on X (left = position, right = width) stretched on Y (top/bottom = insets).
		NeedleSlot->SetAnchors(FAnchors(X, 0.f, X, 1.f));
		NeedleSlot->SetOffsets(FMargin(-NeedleWidth * 0.5f, -NeedleOverhang, NeedleWidth, -NeedleOverhang));
	}
}
