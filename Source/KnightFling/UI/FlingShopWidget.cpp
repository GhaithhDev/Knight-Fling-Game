#include "UI/FlingShopWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FlingGameState.h"
#include "Engine/World.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Settings/FlingProgressSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingRoadPickerWidget.h"
#include "UI/FlingUIStyle.h"
#include "UI/FlingUpgradeRowWidget.h"

namespace
{
	/** Width of the sheet and its gap to the right edge of the screen, in pixels at 1080p. */
	constexpr float SheetWidth = 900.f;
	constexpr float SheetMargin = 60.f;

	const FMargin TabPadding(26.f, 7.f);

	/** The page being shown keeps the button colour; the other is only an outline on the paper. */
	void ShowTab(UButton* Tab, bool bCurrent)
	{
		const UFlingUISettings* S = GetDefault<UFlingUISettings>();
		if (!Tab)
		{
			return;
		}
		FlingUIStyle::SetButtonColor(*Tab, bCurrent ? S->InkColor : S->DisabledButtonColor, TabPadding);
	}

	/** The table's column names, lined up with the rows below. */
	UHorizontalBox* MakeTableHeader(UWidgetTree& Tree)
	{
		const UFlingUISettings* S = GetDefault<UFlingUISettings>();
		const FText Names[] = {
			NSLOCTEXT("Fling", "ColumnUpgrade", "UPGRADE"), NSLOCTEXT("Fling", "ColumnEffect", "CURRENT  /  NEXT"), NSLOCTEXT("Fling", "ColumnCost", "COST") };

		UHorizontalBox* Header = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
		{
			UTextBlock* Name = FlingUIStyle::MakeText(Tree, EFlingText::Body, Names[Index], S->SmallFontSize, S->GoldOnDarkColor);
			Name->SetJustification(ETextJustify::Left);
			FSlateChildSize Size(ESlateSizeRule::Fill);
			Size.Value = UFlingUpgradeRowWidget::ColumnShares[Index];
			Header->AddChildToHorizontalBox(Name)->SetSize(Size);
		}
		return Header;
	}
}

void UFlingShopWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (FlingButton)
	{
		FlingButton->OnClicked.AddDynamic(this, &UFlingShopWidget::HandleFlingClicked);
	}
	if (MapButton)
	{
		MapButton->OnClicked.AddDynamic(this, &UFlingShopWidget::HandleMapClicked);
	}
	if (UpgradesTab)
	{
		UpgradesTab->OnClicked.AddDynamic(this, &UFlingShopWidget::HandleUpgradesTab);
	}
	if (RoadsTab)
	{
		RoadsTab->OnClicked.AddDynamic(this, &UFlingShopWidget::HandleRoadsTab);
	}
	CreateRows();
	CreateRoadPicker();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingShopWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Tree.RootWidget = Root;

	USizeBox* Width = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Width->SetWidthOverride(SheetWidth);
	FlingUIStyle::Place(*Root, *Width, FVector2D(1.f, 0.5f), FVector2D(1.f, 0.5f), FVector2D(-SheetMargin, 0.f));
	UBorder* Sheet = FlingUIStyle::MakePanel(Tree, S->PaperColor, FMargin(32.f, 22.f));
	Width->AddChild(Sheet);
	Panel = Sheet;

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Sheet->SetContent(Column);

	// Title on the left, the balance always in view on the right.
	UHorizontalBox* Heading = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Column->AddChildToVerticalBox(Heading);
	TitleText = FlingUIStyle::MakeText(Tree, EFlingText::Heading, S->ShopTitle, S->HugeFontSize, S->InkColor);
	TitleText->SetJustification(ETextJustify::Left);
	Heading->AddChildToHorizontalBox(TitleText)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UHorizontalBoxSlot* GoldSlot = Heading->AddChildToHorizontalBox(FlingUIStyle::MakeText(Tree, EFlingText::Body, S->GoldLabel, S->MediumFontSize, S->MutedTextColor));
	GoldSlot->SetVerticalAlignment(VAlign_Center);
	GoldSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
	WalletText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::AsNumber(0), S->LargeFontSize, S->GoldColor);
	Heading->AddChildToHorizontalBox(WalletText)->SetVerticalAlignment(VAlign_Center);

	UHorizontalBox* TabRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBox* PageRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Column->AddChildToVerticalBox(PageRow)->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	PageRow->AddChildToHorizontalBox(TabRow);
	Tabs = TabRow;
	UpgradesTab = FlingUIStyle::MakeButton(Tree, S->UpgradesTabLabel, S->SmallFontSize);
	RoadsTab = FlingUIStyle::MakeButton(Tree, S->RoadsTabLabel, S->SmallFontSize);
	TabRow->AddChildToHorizontalBox(UpgradesTab)->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	TabRow->AddChildToHorizontalBox(RoadsTab);
	PageRow->AddChildToHorizontalBox(Tree.ConstructWidget<USpacer>(USpacer::StaticClass()))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MapButton = FlingUIStyle::MakeButton(Tree, S->MapLabel, S->SmallFontSize);
	FlingUIStyle::SetButtonColor(*MapButton, S->RoadArrowColor, TabPadding);
	PageRow->AddChildToHorizontalBox(MapButton);

	UVerticalBox* Upgrades = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChildToVerticalBox(Upgrades);
	UpgradesPage = Upgrades;
	RoadsPage = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChildToVerticalBox(RoadsPage);

	UBorder* Table = FlingUIStyle::MakePanel(Tree, S->InkColor, FMargin(0.f, 10.f));
	Upgrades->AddChildToVerticalBox(Table)->SetPadding(FMargin(0.f, 12.f));
	RowList = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Table->SetContent(RowList);
	RowList->AddChildToVerticalBox(MakeTableHeader(Tree))->SetPadding(FMargin(26.f, 6.f));

	DetailText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->SmallFontSize, S->MutedTextColor);
	Upgrades->AddChildToVerticalBox(DetailText)->SetHorizontalAlignment(HAlign_Center);

	FlingButton = FlingUIStyle::MakeButton(Tree, S->FlingLabel, S->LargeFontSize);
	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(FlingButton);
	ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 4.f));
}

void UFlingShopWidget::CreateRows()
{
	if (!RowList)
	{
		return;
	}
	UClass* RowClass = GetDefault<UFlingUISettings>()->UpgradeRowWidgetClass.LoadSynchronous();
	if (!RowClass)
	{
		RowClass = UFlingUpgradeRowWidget::StaticClass();
	}
	for (const FFlingUpgradeDefinition& Upgrade : GetDefault<UFlingProgressSettings>()->Upgrades)
	{
		UFlingUpgradeRowWidget* Row = CreateWidget<UFlingUpgradeRowWidget>(this, RowClass);
		if (!Row)
		{
			continue;
		}
		Row->Setup(Upgrade);
		Row->OnBuyRequested.AddDynamic(this, &UFlingShopWidget::HandleBuyRequested);
		Row->OnFocused.AddDynamic(this, &UFlingShopWidget::HandleRowFocused);
		RowList->AddChildToVerticalBox(Row);
		Rows.Add(Row);
	}
}

void UFlingShopWidget::CreateRoadPicker()
{
	UClass* PickerClass = GetDefault<UFlingUISettings>()->RoadPickerWidgetClass.LoadSynchronous();
	RoadPicker = CreateWidget<UFlingRoadPickerWidget>(this, PickerClass ? PickerClass : UFlingRoadPickerWidget::StaticClass());
	if (RoadsPage && RoadPicker)
	{
		RoadsPage->AddChildToVerticalBox(RoadPicker);
	}
}

void UFlingShopWidget::OpenFirstPage()
{
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	const AFlingGameState* State = GetWorld()->GetGameState<AFlingGameState>();
	const bool bHasRoads = Progress && Progress->HasUnlockedJunction();
	if (Tabs)
	{
		Tabs->SetVisibility(bHasRoads ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	const TArray<FName> Found = State ? State->GetRunStats().FoundJunctions : TArray<FName>();
	if (bHasRoads && RoadPicker)
	{
		RoadPicker->Open(Found.IsEmpty() ? NAME_None : Found.Last());
	}
	ShowPage(bHasRoads && State && (!Found.IsEmpty() || State->GetLastReward().Reason == ERunEndReason::ReachedRoadEnd));
}

void UFlingShopWidget::ShowPage(bool bRoads)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (UpgradesPage)
	{
		UpgradesPage->SetVisibility(bRoads ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (RoadsPage)
	{
		RoadsPage->SetVisibility(bRoads ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (TitleText)
	{
		TitleText->SetText(bRoads ? S->RoadsTitle : S->ShopTitle);
	}
	ShowTab(UpgradesTab, !bRoads);
	ShowTab(RoadsTab, bRoads);
}

void UFlingShopWidget::HandleUpgradesTab()
{
	ShowPage(false);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->ButtonFeelPreset, FVector::ZeroVector);
	}
}

void UFlingShopWidget::HandleRoadsTab()
{
	ShowPage(true);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->ButtonFeelPreset, FVector::ZeroVector);
	}
}

void UFlingShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this))
	{
		Progress->OnProgressChanged.AddDynamic(this, &UFlingShopWidget::HandleProgressChanged);
	}
}

void UFlingShopWidget::NativeDestruct()
{
	if (UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this))
	{
		Progress->OnProgressChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UFlingShopWidget::Open()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	OpenFirstPage();
	Refresh();

	Tweener.Pop(Panel, S->PopSeconds, 0.f, 0.f, ESlateVisibility::SelfHitTestInvisible);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		Tweener.Pop(Rows[Index], S->PopSeconds, S->PopSeconds + Index * S->StaggerSeconds * 0.5f, 0.8f, ESlateVisibility::SelfHitTestInvisible);
	}
	if (Rows.Num() > 0)
	{
		ShowDetail(Rows[0]->GetUpgrade().Id);
	}
	OpenTime = 0.f;
}

void UFlingShopWidget::Close()
{
	OpenTime = -1.f;
	if (!Panel)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	TWeakObjectPtr<UFlingShopWidget> WeakThis(this);
	Tweener.Exit(Panel, GetDefault<UFlingUISettings>()->ExitSeconds, 0.f,
		[WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->SetVisibility(ESlateVisibility::Collapsed);
			}
		});
}

void UFlingShopWidget::Refresh()
{
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	if (!Progress)
	{
		return;
	}
	if (WalletText)
	{
		WalletText->SetText(FText::AsNumber(Progress->GetCoins()));
	}
	for (UFlingUpgradeRowWidget* Row : Rows)
	{
		const FName Id = Row->GetUpgrade().Id;
		Row->Refresh(Progress->GetUpgradeLevel(Id), Progress->GetUpgradeCost(Id), Progress->CanAfford(Id));
	}
	ShowDetail(DetailUpgrade);
	if (RoadPicker)
	{
		RoadPicker->Refresh();
	}
}

void UFlingShopWidget::ShowDetail(FName UpgradeId)
{
	DetailUpgrade = UpgradeId;
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	const FFlingUpgradeDefinition* Upgrade = GetDefault<UFlingProgressSettings>()->FindUpgrade(UpgradeId);
	if (!DetailText || !Progress || !Upgrade)
	{
		return;
	}
	DetailText->SetText(FText::Format(NSLOCTEXT("Fling", "UpgradeDetail", "{0}: {1}  Level {2} of {3}."),
		Upgrade->DisplayName, Upgrade->Description, FText::AsNumber(Progress->GetUpgradeLevel(UpgradeId)), FText::AsNumber(Upgrade->MaxLevel)));
}

void UFlingShopWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);

	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (OpenTime < 0.f || !FlingButton)
	{
		return;
	}
	OpenTime += InDeltaTime;
	if (OpenTime > S->PopSeconds)
	{
		// Fling! breathes so the way back into the game is obvious.
		const float Phase = (OpenTime - S->PopSeconds) / FMath::Max(S->PulseSeconds, 0.01f);
		const float Scale = FMath::Lerp(1.f, S->PulseScale, 0.5f - 0.5f * FMath::Cos(Phase * 2.f * PI));
		FlingButton->SetRenderScale(FVector2D(Scale, Scale));
	}
}

void UFlingShopWidget::HandleProgressChanged()
{
	if (GetVisibility() != ESlateVisibility::Collapsed)
	{
		Refresh();
	}
}

void UFlingShopWidget::HandleBuyRequested(FName UpgradeId)
{
	UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this);
	if (!Progress || !Feel)
	{
		return;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (!Progress->TryBuyUpgrade(UpgradeId))
	{
		Feel->Play(S->CannotAffordFeelPreset, FVector::ZeroVector);
		return;
	}
	Tweener.Punch(WalletText, S->CounterPunch, S->PopSeconds);
	for (UFlingUpgradeRowWidget* Row : Rows)
	{
		if (Row->GetUpgrade().Id == UpgradeId)
		{
			Row->PlayBought();
		}
	}
	Feel->Play(S->UpgradeBoughtFeelPreset, FVector::ZeroVector);
}

void UFlingShopWidget::HandleRowFocused(FName UpgradeId)
{
	ShowDetail(UpgradeId);
}

void UFlingShopWidget::HandleFlingClicked()
{
	OnFling.Broadcast();
}
