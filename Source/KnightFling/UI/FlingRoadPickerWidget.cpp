#include "UI/FlingRoadPickerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingRoadSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingRoadArrowsWidget.h"
#include "UI/FlingUIStyle.h"

namespace
{
	constexpr EFlingTurn Turns[] = { EFlingTurn::Left, EFlingTurn::Forward, EFlingTurn::Right };

	/** Height of the arrow picture, and where the price and the name sit in it, in pixels at 1080p. */
	constexpr float PictureHeight = 480.f;
	constexpr float CostY = 42.f;
	constexpr float NameY = 100.f;

	/** How much a way's name grows for a moment when pointed at (0.2 = 20%). */
	constexpr float ChoosePunch = 0.2f;

	/** A button over a whole column that only shows through what is painted under it. */
	UButton* MakeClearButton(UWidgetTree& Tree)
	{
		UButton* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor::Transparent);
		return Button;
	}
}

void UFlingRoadPickerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.AddDynamic(this, &UFlingRoadPickerWidget::HandleConfirm);
	}
	if (NextJunctionButton)
	{
		NextJunctionButton->OnClicked.AddDynamic(this, &UFlingRoadPickerWidget::HandleNextJunction);
	}
}

void UFlingRoadPickerWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Tree.RootWidget = Column;
	JunctionText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->MediumFontSize, S->MutedTextColor);
	Column->AddChildToVerticalBox(JunctionText)->SetHorizontalAlignment(HAlign_Center);

	USizeBox* Frame = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Frame->SetHeightOverride(PictureHeight);
	Column->AddChildToVerticalBox(Frame)->SetPadding(FMargin(0.f, 14.f, 0.f, 6.f));
	UCanvasPanel* Picture = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Frame->AddChild(Picture);
	ArrowPicture = Tree.ConstructWidget<UFlingRoadArrowsWidget>(UFlingRoadArrowsWidget::StaticClass());
	ArrowPicture->SetVisibility(ESlateVisibility::HitTestInvisible);
	FlingUIStyle::Stretch(*Picture, *ArrowPicture, FAnchors(0.f, 0.f, 1.f, 1.f));

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Turns); ++Index)
	{
		const float Middle = (Index + 0.5f) / UE_ARRAY_COUNT(Turns);
		CostTexts.Add(FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->LargeFontSize, S->GoldColor));
		NameTexts.Add(FlingUIStyle::MakeText(Tree, EFlingText::Heading, FText::GetEmpty(), S->MediumFontSize, S->InkColor));
		FlingUIStyle::Place(*Picture, *CostTexts.Last(), FVector2D(Middle, 0.f), FVector2D(0.5f, 0.5f), FVector2D(0.f, CostY));
		FlingUIStyle::Place(*Picture, *NameTexts.Last(), FVector2D(Middle, 0.f), FVector2D(0.5f, 0.5f), FVector2D(0.f, NameY));

		UButton* Press = MakeClearButton(Tree);
		FlingUIStyle::Stretch(*Picture, *Press, FAnchors(static_cast<float>(Index) / UE_ARRAY_COUNT(Turns), 0.f, static_cast<float>(Index + 1) / UE_ARRAY_COUNT(Turns), 1.f));
		switch (Turns[Index])
		{
		case EFlingTurn::Left: Press->OnClicked.AddDynamic(this, &UFlingRoadPickerWidget::HandleLeft); break;
		case EFlingTurn::Forward: Press->OnClicked.AddDynamic(this, &UFlingRoadPickerWidget::HandleForward); break;
		case EFlingTurn::Right: Press->OnClicked.AddDynamic(this, &UFlingRoadPickerWidget::HandleRight); break;
		}
	}

	DetailText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->SmallFontSize, S->MutedTextColor);
	Column->AddChildToVerticalBox(DetailText)->SetHorizontalAlignment(HAlign_Center);
	ConfirmButton = FlingUIStyle::MakeButton(Tree, S->ConfirmRoadLabel, S->MediumFontSize);
	UVerticalBoxSlot* ConfirmSlot = Column->AddChildToVerticalBox(ConfirmButton);
	ConfirmSlot->SetHorizontalAlignment(HAlign_Center);
	ConfirmSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	NextJunctionButton = FlingUIStyle::MakeButton(Tree, S->NextJunctionLabel, S->SmallFontSize);
	UVerticalBoxSlot* NextSlot = Column->AddChildToVerticalBox(NextJunctionButton);
	NextSlot->SetHorizontalAlignment(HAlign_Center);
	NextSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
}

TArray<AFlingJunction*> UFlingRoadPickerWidget::FindUnlockedJunctions() const
{
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	const UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	if (!Progress || !Roads)
	{
		return {};
	}
	TArray<AFlingJunction*> Found = Roads->FindAllJunctions();
	Found.RemoveAll([Progress](const AFlingJunction* Junction) { return !Progress->IsJunctionUnlocked(Junction->GetJunctionId()); });
	return Found;
}

void UFlingRoadPickerWidget::Open(FName InJunctionId)
{
	const TArray<AFlingJunction*> Unlocked = FindUnlockedJunctions();
	if (Unlocked.IsEmpty())
	{
		return;
	}
	AFlingJunction* const* Wanted = Unlocked.FindByPredicate([InJunctionId](const AFlingJunction* Junction) { return Junction->GetJunctionId() == InJunctionId; });
	if (NextJunctionButton)
	{
		NextJunctionButton->SetVisibility(Unlocked.Num() > 1 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	ShowJunction(Wanted ? **Wanted : *Unlocked.Last());
}

void UFlingRoadPickerWidget::ShowJunction(AFlingJunction& Junction)
{
	JunctionId = Junction.GetJunctionId();
	const TArray<AFlingRoad*> SideRoads = UFlingRoadSubsystem::Get(this)->FindSideRoads(Junction);
	const FName Picked = UFlingProgressSubsystem::Get(this)->GetPickedRoad(JunctionId);

	Ways.Reset();
	Chosen = Junction.GetRoadTurn();
	for (const EFlingTurn Turn : Turns)
	{
		FWay& Way = Ways.AddDefaulted_GetRef();
		Way.Turn = Turn;
		if (Turn == Junction.GetRoadTurn())
		{
			Way.bOpen = true;
			Way.RoadName = Junction.GetRoad() ? Junction.GetRoad()->GetDisplayName() : FText::GetEmpty();
		}
		else if (AFlingRoad* const* Side = SideRoads.FindByPredicate([Turn](const AFlingRoad* Road) { return Road->GetTurn() == Turn; }))
		{
			Way.bOpen = true;
			Way.RoadId = (*Side)->GetRoadId();
			Way.RoadName = (*Side)->GetDisplayName();
			Chosen = Way.RoadId == Picked ? Turn : Chosen;
		}
	}
	if (JunctionText)
	{
		JunctionText->SetText(Junction.GetDisplayName());
	}
	Refresh();
}

const UFlingRoadPickerWidget::FWay* UFlingRoadPickerWidget::FindChosen() const
{
	return Ways.FindByPredicate([this](const FWay& Way) { return Way.Turn == Chosen; });
}

void UFlingRoadPickerWidget::Refresh()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	const FWay* ChosenWay = FindChosen();
	if (!Progress || !ChosenWay)
	{
		return;
	}
	const FName Picked = Progress->GetPickedRoad(JunctionId);
	const FText TurnNames[] = { S->LeftLabel, S->ForwardLabel, S->RightLabel };

	TArray<FFlingRoadArrow> Arrows;
	for (int32 Index = 0; Index < Ways.Num(); ++Index)
	{
		const FWay& Way = Ways[Index];
		FFlingRoadArrow& Arrow = Arrows.AddDefaulted_GetRef();
		Arrow.bOpen = Way.bOpen;
		Arrow.bChosen = Way.Turn == Chosen;
		Arrow.bTaken = Way.bOpen && Way.RoadId == Picked;
		if (CostTexts.IsValidIndex(Index) && NameTexts.IsValidIndex(Index))
		{
			const int32 Cost = Progress->GetPickCost(JunctionId, Way.RoadId);
			const bool bPriced = Way.bOpen && !Arrow.bTaken;
			CostTexts[Index]->SetText(!bPriced ? FText::GetEmpty() : Cost > 0 ? FText::Format(S->RoadCostFormat, FText::AsNumber(Cost)) : S->FreeLabel);
			NameTexts[Index]->SetText(TurnNames[Index]);
			NameTexts[Index]->SetColorAndOpacity(FSlateColor(!Way.bOpen ? S->DisabledButtonColor : Arrow.bChosen ? S->AccentColor : S->InkColor));
		}
	}
	if (ArrowPicture)
	{
		ArrowPicture->Show(Arrows);
	}
	const bool bTaken = ChosenWay->bOpen && ChosenWay->RoadId == Picked;
	if (DetailText)
	{
		DetailText->SetText(!ChosenWay->bOpen ? S->RoadClosedText : FText::Format(bTaken ? S->RoadTakenFormat : S->RoadChosenFormat, ChosenWay->RoadName));
	}
	if (ConfirmButton)
	{
		ConfirmButton->SetIsEnabled(ChosenWay->bOpen && !bTaken);
	}
}

void UFlingRoadPickerWidget::Choose(EFlingTurn Turn)
{
	Chosen = Turn;
	Refresh();
	const int32 Index = Ways.IndexOfByPredicate([Turn](const FWay& Way) { return Way.Turn == Turn; });
	if (NameTexts.IsValidIndex(Index))
	{
		Tweener.Punch(NameTexts[Index], ChoosePunch, GetDefault<UFlingUISettings>()->PopSeconds);
	}
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->ButtonFeelPreset, FVector::ZeroVector);
	}
}

void UFlingRoadPickerWidget::HandleConfirm()
{
	const FWay* Way = FindChosen();
	UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this);
	if (!Way || !Way->bOpen || !Progress || !Feel)
	{
		return;
	}
	const bool bPicked = Progress->TryPickRoad(JunctionId, Way->RoadId);
	Feel->Play(bPicked ? GetDefault<UFlingRoadSettings>()->RoadPickedFeelPreset : GetDefault<UFlingUISettings>()->CannotAffordFeelPreset, FVector::ZeroVector);
	if (bPicked)
	{
		// The stamp lands on the whole picture: the seal has just moved to this way.
		Tweener.Punch(ArrowPicture, 0.04f, GetDefault<UFlingUISettings>()->PopSeconds);
	}
}

void UFlingRoadPickerWidget::HandleNextJunction()
{
	const TArray<AFlingJunction*> Unlocked = FindUnlockedJunctions();
	const int32 Current = Unlocked.IndexOfByPredicate([this](const AFlingJunction* Junction) { return Junction->GetJunctionId() == JunctionId; });
	if (!Unlocked.IsEmpty())
	{
		ShowJunction(*Unlocked[(Current + 1) % Unlocked.Num()]);
	}
}

void UFlingRoadPickerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}
