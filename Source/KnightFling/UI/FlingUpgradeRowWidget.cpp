#include "UI/FlingUpgradeRowWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	const FMargin RowPadding(26.f, 10.f);

	/** How much the row grows for a moment when bought (0.05 = 5%). */
	constexpr float BoughtPunch = 0.05f;

	/** Dimming of a price the player can't afford (0 to 1). */
	constexpr float UnaffordableOpacity = 0.45f;

	void SetShare(UHorizontalBoxSlot& Slot, float Share)
	{
		FSlateChildSize Size(ESlateSizeRule::Fill);
		Size.Value = Share;
		Slot.SetSize(Size);
		Slot.SetVerticalAlignment(VAlign_Center);
	}
}

void UFlingUpgradeRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (BuyButton)
	{
		BuyButton->OnClicked.AddDynamic(this, &UFlingUpgradeRowWidget::HandleClicked);
		BuyButton->OnHovered.AddDynamic(this, &UFlingUpgradeRowWidget::HandleHovered);
		BuyButton->OnUnhovered.AddDynamic(this, &UFlingUpgradeRowWidget::HandleUnhovered);
	}
}

void UFlingUpgradeRowWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	BuyButton = Tree.ConstructWidget<UButton>(UButton::StaticClass());
	FlingUIStyle::SetButtonColor(*BuyButton, S->InkColor, RowPadding);
	BuyButton->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Tree.RootWidget = BuyButton;

	UHorizontalBox* Columns = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	BuyButton->SetContent(Columns);
	CastChecked<UButtonSlot>(Columns->Slot)->SetHorizontalAlignment(HAlign_Fill);

	const auto MakeCell = [&Tree, S]()
	{
		UTextBlock* Cell = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->MediumFontSize, S->PaperColor);
		Cell->SetJustification(ETextJustify::Left);
		return Cell;
	};
	NameText = MakeCell();
	SetShare(*Columns->AddChildToHorizontalBox(NameText), ColumnShares[0]);

	UHorizontalBox* Effect = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	CurrentText = MakeCell();
	NextText = MakeCell();
	Effect->AddChildToHorizontalBox(CurrentText);
	Effect->AddChildToHorizontalBox(NextText);
	SetShare(*Columns->AddChildToHorizontalBox(Effect), ColumnShares[1]);

	CostText = MakeCell();
	SetShare(*Columns->AddChildToHorizontalBox(CostText), ColumnShares[2]);
}

void UFlingUpgradeRowWidget::Setup(const FFlingUpgradeDefinition& InUpgrade)
{
	Upgrade = InUpgrade;
	if (NameText)
	{
		NameText->SetText(Upgrade.DisplayName);
	}
}

void UFlingUpgradeRowWidget::Refresh(int32 Level, int32 Cost, bool bAffordable)
{
	const bool bMaxed = Cost == INDEX_NONE;
	const auto ValueAt = [this](int32 AtLevel)
	{
		const float Base = GetDefault<UFlingProgressSettings>()->GetBaseStat(Upgrade.Stat);
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = 2;
		return FText::AsNumber((Base + AtLevel * Upgrade.ValuePerLevel) * Upgrade.ValueDisplayScale, &Options);
	};
	if (CurrentText)
	{
		CurrentText->SetText(bMaxed ? FText::Format(Upgrade.ValueFormat, ValueAt(Level)) : FText::Format(NSLOCTEXT("Fling", "EffectNow", "{0} to "), ValueAt(Level)));
	}
	if (NextText)
	{
		NextText->SetText(bMaxed ? FText::GetEmpty() : FText::Format(Upgrade.ValueFormat, ValueAt(Level + 1)));
	}
	if (CostText)
	{
		CostText->SetText(bMaxed ? GetDefault<UFlingUISettings>()->MaxLabel : FText::AsNumber(Cost));
		CostText->SetRenderOpacity(bAffordable || bMaxed ? 1.f : UnaffordableOpacity);
	}
}

void UFlingUpgradeRowWidget::ShowFocus(bool bFocused)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (NextText)
	{
		NextText->SetColorAndOpacity(FSlateColor(bFocused ? S->GoldOnDarkColor : S->PaperColor));
	}
}

void UFlingUpgradeRowWidget::PlayBought()
{
	Tweener.Punch(BuyButton, BoughtPunch, GetDefault<UFlingUISettings>()->PopSeconds);
}

void UFlingUpgradeRowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}

void UFlingUpgradeRowWidget::HandleClicked()
{
	OnBuyRequested.Broadcast(Upgrade.Id);
}

void UFlingUpgradeRowWidget::HandleHovered()
{
	ShowFocus(true);
	OnFocused.Broadcast(Upgrade.Id);
}

void UFlingUpgradeRowWidget::HandleUnhovered()
{
	ShowFocus(false);
}
