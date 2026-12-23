#include "UI/FlingShopWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Settings/FlingProgressSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"
#include "UI/FlingUpgradeRowWidget.h"

namespace
{
	/** Width of the sheet and its gap to the right edge of the screen, in pixels at 1080p. */
	constexpr float SheetWidth = 900.f;
	constexpr float SheetMargin = 60.f;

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
	CreateRows();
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
	UTextBlock* Title = FlingUIStyle::MakeText(Tree, EFlingText::Heading, S->ShopTitle, S->HugeFontSize, S->InkColor);
	Title->SetJustification(ETextJustify::Left);
	Heading->AddChildToHorizontalBox(Title)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UHorizontalBoxSlot* GoldSlot = Heading->AddChildToHorizontalBox(FlingUIStyle::MakeText(Tree, EFlingText::Body, S->GoldLabel, S->MediumFontSize, S->MutedTextColor));
	GoldSlot->SetVerticalAlignment(VAlign_Center);
	GoldSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
	WalletText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::AsNumber(0), S->LargeFontSize, S->GoldColor);
	Heading->AddChildToHorizontalBox(WalletText)->SetVerticalAlignment(VAlign_Center);

	UBorder* Table = FlingUIStyle::MakePanel(Tree, S->InkColor, FMargin(0.f, 10.f));
	Column->AddChildToVerticalBox(Table)->SetPadding(FMargin(0.f, 12.f));
	RowList = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Table->SetContent(RowList);
	RowList->AddChildToVerticalBox(MakeTableHeader(Tree))->SetPadding(FMargin(26.f, 6.f));

	DetailText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->SmallFontSize, S->MutedTextColor);
	Column->AddChildToVerticalBox(DetailText)->SetHorizontalAlignment(HAlign_Center);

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
