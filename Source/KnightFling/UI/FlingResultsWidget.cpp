#include "UI/FlingResultsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Width of the results panel, in pixels at 1080p. */
	constexpr float PanelWidth = 720.f;

	/** Height kept for the skip hint and the button that replaces it, in pixels. */
	constexpr float ActionHeight = 74.f;
}

void UFlingResultsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (ContinueButton)
	{
		ContinueButton->OnClicked.AddDynamic(this, &UFlingResultsWidget::HandleContinueClicked);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingResultsWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Tree.RootWidget = Root;

	UImage* Backdrop = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	Backdrop->SetColorAndOpacity(S->InkColor.CopyWithNewOpacity(S->ResultsShadeOpacity));
	FlingUIStyle::Stretch(*Root, *Backdrop, FAnchors(0.f, 0.f, 1.f, 1.f));

	USizeBox* Width = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Width->SetWidthOverride(PanelWidth);
	UBorder* PanelBorder = FlingUIStyle::MakePanel(Tree, S->PaperColor, FMargin(44.f, 24.f));
	Width->AddChild(PanelBorder);
	FlingUIStyle::Place(*Root, *Width, FVector2D(0.5f, 0.45f), FVector2D(0.5f, 0.5f));
	Panel = PanelBorder;

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PanelBorder->SetContent(Column);

	TitleText = FlingUIStyle::MakeText(Tree, EFlingText::Heading, S->ResultsTitle, S->HugeFontSize, S->InkColor);
	Column->AddChildToVerticalBox(TitleText)->SetHorizontalAlignment(HAlign_Center);

	SubtitleText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->SmallFontSize, S->MutedTextColor);
	SubtitleText->SetAutoWrapText(true);
	Column->AddChildToVerticalBox(SubtitleText)->SetHorizontalAlignment(HAlign_Center);

	// The "new best" stamp lands between the word Distance and its number.
	UOverlay* Rows = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Column->AddChildToVerticalBox(Rows)->SetPadding(FMargin(0.f, 20.f));
	RowList = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Rows->AddChildToOverlay(RowList)->SetHorizontalAlignment(HAlign_Fill);
	NewBestText = FlingUIStyle::MakeText(Tree, EFlingText::Heading, S->NewBestLabel, S->LargeFontSize, S->AccentColor);
	NewBestText->SetRenderTransformAngle(-7.f);
	Rows->AddChildToOverlay(NewBestText)->SetHorizontalAlignment(HAlign_Center);

	USizeBox* Action = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Action->SetHeightOverride(ActionHeight);
	Column->AddChildToVerticalBox(Action)->SetHorizontalAlignment(HAlign_Center);
	UOverlay* ActionStack = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	Action->AddChild(ActionStack);
	SkipText = FlingUIStyle::MakeText(Tree, EFlingText::Body, S->SkipPrompt, S->SmallFontSize, S->MutedTextColor);
	ContinueButton = FlingUIStyle::MakeButton(Tree, S->ContinueLabel, S->MediumFontSize);
	for (UWidget* Child : { static_cast<UWidget*>(SkipText), static_cast<UWidget*>(ContinueButton) })
	{
		UOverlaySlot* ActionSlot = ActionStack->AddChildToOverlay(Child);
		ActionSlot->SetHorizontalAlignment(HAlign_Center);
		ActionSlot->SetVerticalAlignment(VAlign_Center);
	}
}

void UFlingResultsWidget::ShowResults(const FFlingRunStats& Stats, const FFlingRunReward& Reward)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const bool bDemoEnd = Reward.Reason == ERunEndReason::ReachedDemoEnd;
	const bool bRoadEnd = Reward.Reason == ERunEndReason::ReachedRoadEnd;
	const FText& Subtitle = bDemoEnd ? S->DemoEndSubtitle : bRoadEnd ? S->RoadEndSubtitle
		: Stats.FoundJunctions.IsEmpty() ? FText::GetEmpty() : S->JunctionFoundSubtitle;

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (TitleText)
	{
		TitleText->SetText(bDemoEnd ? S->DemoEndTitle : bRoadEnd ? S->RoadEndTitle : S->ResultsTitle);
	}
	if (SubtitleText)
	{
		SubtitleText->SetText(Subtitle);
		SubtitleText->SetVisibility(Subtitle.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	CountUps.Reset();
	RevealTime = 0.f;
	NextTickTime = 0.f;
	bRevealing = true;
	bNewBest = Reward.bNewBest;
	ContinueShownAt = -1.f;
	if (RowList)
	{
		RowList->ClearChildren();
	}

	const FText Plain = NSLOCTEXT("Fling", "RowNumber", "{0}");
	const FText Plus = NSLOCTEXT("Fling", "RowPlus", "+{0}");
	AddRow(NSLOCTEXT("Fling", "RowDistance", "Distance"), FMath::FloorToInt(Stats.DistanceMeters), NSLOCTEXT("Fling", "RowMeters", "{0} m"), true);
	AddRow(NSLOCTEXT("Fling", "RowGold", "Gold"), Reward.TotalCoins, Plus, true);
	AddRow(NSLOCTEXT("Fling", "RowPickups", "Grabbed on the way"), Reward.PickupCoins, Plus, false);
	AddRow(NSLOCTEXT("Fling", "RowDistanceBonus", "For the distance"), Reward.DistanceCoins, Plus, false);
	if (Reward.BonusCoins > 0)
	{
		AddRow(bRoadEnd ? NSLOCTEXT("Fling", "RowTreasure", "From the treasure") : NSLOCTEXT("Fling", "RowDemoBonus", "For reaching the tower"), Reward.BonusCoins, Plus, false);
	}
	AddRow(NSLOCTEXT("Fling", "RowBonks", "Guards and crates bonked"), Stats.Bonks, Plain, false);
	AddRow(NSLOCTEXT("Fling", "RowCombo", "Best combo"), Stats.BestCombo, Plain, false);

	// Everything is in once the last number finishes counting.
	ContinueTime = (CountUps.Num() > 0 ? CountUps.Last().StartTime : 0.f) + S->CountUpSeconds;

	if (NewBestText)
	{
		NewBestText->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ContinueButton)
	{
		ContinueButton->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (SkipText)
	{
		SkipText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	Tweener.Pop(Panel, S->PopSeconds, 0.f, 0.f, ESlateVisibility::SelfHitTestInvisible);
}

void UFlingResultsWidget::AddRow(const FText& Label, int32 Value, const FText& Format, bool bHighlight)
{
	if (!RowList)
	{
		return;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const EFlingText Kind = bHighlight ? EFlingText::Heading : EFlingText::Body;
	const int32 FontSize = bHighlight ? S->LargeFontSize : S->SmallFontSize;
	const FLinearColor Color = bHighlight ? S->InkColor : S->MutedTextColor;

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Row->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	UTextBlock* LabelText = FlingUIStyle::MakeText(*WidgetTree, Kind, Label, FontSize, Color);
	LabelText->SetJustification(ETextJustify::Left);
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText);
	LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	UTextBlock* ValueText = FlingUIStyle::MakeText(*WidgetTree, EFlingText::Body, FormatValue(Format, 0), FontSize, Color);
	ValueText->SetJustification(ETextJustify::Right);
	Row->AddChildToHorizontalBox(ValueText)->SetVerticalAlignment(VAlign_Center);

	RowList->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, bHighlight ? 4.f : 7.f, 0.f, 0.f));

	// Rows start after the panel has popped in, one stagger apart.
	const float StartTime = S->PopSeconds + CountUps.Num() * S->StaggerSeconds;
	Tweener.Pop(Row, S->PopSeconds, StartTime, 0.5f);

	FCountUp& CountUp = CountUps.AddDefaulted_GetRef();
	CountUp.Text = ValueText;
	CountUp.Target = Value;
	CountUp.StartTime = StartTime;
	CountUp.Format = Format;
}

void UFlingResultsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);

	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	RevealTime += InDeltaTime;

	if (bRevealing)
	{
		for (const FCountUp& CountUp : CountUps)
		{
			const float Alpha = FMath::Clamp((RevealTime - CountUp.StartTime) / S->CountUpSeconds, 0.f, 1.f);
			if (CountUp.Text.IsValid())
			{
				const int32 Value = FMath::RoundToInt(CountUp.Target * FlingEasing::Evaluate(EFlingEase::QuadOut, Alpha));
				CountUp.Text->SetText(FormatValue(CountUp.Format, Value));
			}
		}
		PlayTallyTick();
		if (RevealTime >= ContinueTime)
		{
			bRevealing = false;
			ShowContinue();
		}
	}
	else if (ContinueButton && ContinueShownAt >= 0.f && RevealTime > ContinueShownAt + S->PopSeconds)
	{
		// The button breathes once it has popped in, so the player knows where to go next.
		const float Phase = (RevealTime - ContinueShownAt) / FMath::Max(S->PulseSeconds, 0.01f);
		const float Breath = 0.5f - 0.5f * FMath::Cos(Phase * 2.f * PI);
		const float Scale = FMath::Lerp(1.f, S->PulseScale, Breath);
		ContinueButton->SetRenderScale(FVector2D(Scale, Scale));
	}
}

void UFlingResultsWidget::PlayTallyTick()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const bool bCounting = CountUps.ContainsByPredicate([this, S](const FCountUp& Row)
	{
		return Row.Target > 0 && RevealTime >= Row.StartTime && RevealTime < Row.StartTime + S->CountUpSeconds;
	});
	UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this);
	if (Feel && bCounting && RevealTime >= NextTickTime)
	{
		NextTickTime = RevealTime + S->TallyTickSeconds;
		Feel->Play(S->TallyFeelPreset, FVector::ZeroVector);
	}
}

void UFlingResultsWidget::AdvanceOrSkip()
{
	if (bRevealing)
	{
		FinishReveal();
		return;
	}
	if (ContinueShownAt >= 0.f)
	{
		OnContinue.Broadcast();
	}
}

void UFlingResultsWidget::FinishReveal()
{
	// Skipping still lands the payoff: every row shows its final number and the badge still pops.
	for (const FCountUp& CountUp : CountUps)
	{
		if (CountUp.Text.IsValid())
		{
			CountUp.Text->SetText(FormatValue(CountUp.Format, CountUp.Target));
		}
	}
	if (RowList)
	{
		for (UWidget* Row : RowList->GetAllChildren())
		{
			Tweener.Cancel(Row);
			Row->SetVisibility(ESlateVisibility::HitTestInvisible);
			Row->SetRenderScale(FVector2D(1.f, 1.f));
			Row->SetRenderOpacity(1.f);
		}
	}
	bRevealing = false;
	ShowContinue();
}

void UFlingResultsWidget::ShowContinue()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (bNewBest && NewBestText)
	{
		Tweener.Pop(NewBestText, S->PopSeconds, 0.f, 0.f);
	}
	if (SkipText)
	{
		SkipText->SetVisibility(ESlateVisibility::Hidden);
	}
	if (ContinueButton)
	{
		Tweener.Pop(ContinueButton, S->PopSeconds, 0.f, 0.f, ESlateVisibility::Visible);
	}
	ContinueShownAt = RevealTime;
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(bNewBest ? S->NewBestFeelPreset : S->TallyDoneFeelPreset, FVector::ZeroVector);
	}
}

void UFlingResultsWidget::Hide()
{
	bRevealing = false;
	ContinueShownAt = -1.f;
	if (!Panel)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	if (NewBestText)
	{
		NewBestText->SetVisibility(ESlateVisibility::Collapsed);
	}
	TWeakObjectPtr<UFlingResultsWidget> WeakThis(this);
	Tweener.Exit(Panel, GetDefault<UFlingUISettings>()->ExitSeconds, 0.f,
		[WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->SetVisibility(ESlateVisibility::Collapsed);
			}
		});
}

void UFlingResultsWidget::HandleContinueClicked()
{
	AdvanceOrSkip();
}

FText UFlingResultsWidget::FormatValue(const FText& Format, int32 Value)
{
	return FText::Format(Format, FText::AsNumber(Value));
}
