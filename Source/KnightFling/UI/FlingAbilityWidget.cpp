#include "UI/FlingAbilityWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Diamond height and the gap around each, in pixels at 1080p. */
	constexpr float DiamondSize = 24.f;
	constexpr float DiamondGap = 7.f;
}

void UFlingAbilityWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
}

void UFlingAbilityWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	WidgetTree->RootWidget = Row;

	LabelText = FlingUIStyle::MakeText(*WidgetTree, EFlingText::SceneBody, FText::GetEmpty(), S->MediumFontSize, S->InkColor);
	Row->AddChildToHorizontalBox(LabelText)->SetVerticalAlignment(VAlign_Center);

	Diamonds = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Diamonds->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	UHorizontalBoxSlot* DiamondSlot = Row->AddChildToHorizontalBox(Diamonds);
	DiamondSlot->SetVerticalAlignment(VAlign_Center);
	DiamondSlot->SetPadding(FMargin(DiamondGap * 2.f, 0.f, 0.f, 0.f));
}

void UFlingAbilityWidget::SetLabel(const FText& Label)
{
	if (LabelText)
	{
		LabelText->SetText(Label);
	}
}

void UFlingAbilityWidget::SetCharges(int32 Charges, int32 MaxCharges)
{
	if (!Diamonds)
	{
		return;
	}
	Diamonds->ClearChildren();
	for (int32 Index = 0; Index < MaxCharges; ++Index)
	{
		UWidget* Diamond = FlingUIStyle::MakeDiamond(*WidgetTree, Index < Charges, DiamondSize);
		Diamonds->AddChildToHorizontalBox(Diamond)->SetPadding(FMargin(DiamondGap, DiamondGap));
	}
	if (Charges < ShownCharges)
	{
		const UFlingUISettings* S = GetDefault<UFlingUISettings>();
		Tweener.Punch(Diamonds, S->CounterPunch, S->PopSeconds);
	}
	ShownCharges = Charges;
}

void UFlingAbilityWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}
