#include "UI/FlingComboWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Settings/FlingComboSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Size of the draining bar, in pixels at 1080p. */
	const FVector2D BarSize(210.f, 9.f);
}

void UFlingComboWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingComboWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Tree.RootWidget = Column;

	CountText = FlingUIStyle::MakeText(Tree, EFlingText::SceneHeading, FText::GetEmpty(), S->HugeFontSize, S->AccentColor);
	CountText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	MultiplierText = FlingUIStyle::MakeText(Tree, EFlingText::SceneBody, FText::GetEmpty(), S->MediumFontSize, S->InkColor);
	ShoutText = FlingUIStyle::MakeText(Tree, EFlingText::SceneHeading, FText::GetEmpty(), S->LargeFontSize, S->GoldColor);
	ShoutText->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	USizeBox* BarBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarBox->SetWidthOverride(BarSize.X);
	BarBox->SetHeightOverride(BarSize.Y);
	TimeBar = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	TimeBar->SetColorAndOpacity(S->AccentColor);
	TimeBar->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
	BarBox->AddChild(TimeBar);

	for (UWidget* Child : { static_cast<UWidget*>(CountText), static_cast<UWidget*>(BarBox), static_cast<UWidget*>(MultiplierText), static_cast<UWidget*>(ShoutText) })
	{
		Column->AddChildToVerticalBox(Child)->SetHorizontalAlignment(HAlign_Center);
	}
	ShoutText->SetVisibility(ESlateVisibility::Hidden);
}

void UFlingComboWidget::ShowCombo(int32 Count, int32 Multiplier)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const UFlingComboSettings* Combo = GetDefault<UFlingComboSettings>();
	if (Count < Combo->ShowFromCount)
	{
		if (bShown)
		{
			bShown = false;
			Tweener.Exit(this, S->ExitSeconds);
		}
		return;
	}
	if (CountText)
	{
		CountText->SetText(FText::Format(S->ComboFormat, FText::AsNumber(Count)));
	}
	if (MultiplierText)
	{
		MultiplierText->SetText(FText::Format(S->ComboGoldFormat, FText::AsNumber(Multiplier)));
		MultiplierText->SetVisibility(Multiplier > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (!bShown)
	{
		bShown = true;
		Tweener.Pop(this, S->PopSeconds);
	}
	else
	{
		Tweener.Punch(CountText, S->ComboPunch, S->PopSeconds);
	}
	const FComboMilestone* Milestone = Combo->FindMilestone(Count);
	if (Milestone && ShoutText)
	{
		ShoutText->SetText(Milestone->Label);
		Tweener.PopHoldExit(ShoutText, S->PopSeconds, S->GradeHoldSeconds, S->ExitSeconds);
	}
}

void UFlingComboWidget::SetTimeShare(float Share)
{
	if (TimeBar)
	{
		TimeBar->SetRenderScale(FVector2D(FMath::Clamp(Share, 0.f, 1.f), 1.f));
	}
}

void UFlingComboWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}
