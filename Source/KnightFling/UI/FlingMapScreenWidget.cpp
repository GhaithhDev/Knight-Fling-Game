#include "UI/FlingMapScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Settings/FlingMapSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingMapWidget.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Gap between the parchment and the edges of the screen, in pixels at 1080p. */
	const FMargin SheetMargin(70.f, 40.f);

	/** The Close button sits on the lower roller: its middle, from the bottom of the parchment, in its pixels. */
	constexpr float CloseLift = 42.f;
}

void UFlingMapScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (CloseButton)
	{
		CloseButton->OnClicked.AddDynamic(this, &UFlingMapScreenWidget::HandleMapClicked);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingMapScreenWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;
	UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Tree.RootWidget = Root;

	// Also catches clicks, so nothing behind the map can be pressed.
	UImage* Backdrop = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	Backdrop->SetColorAndOpacity(S->InkColor.CopyWithNewOpacity(S->MapShadeOpacity));
	FlingUIStyle::Stretch(*Root, *Backdrop, FAnchors(0.f, 0.f, 1.f, 1.f));

	UCanvasPanel* Sheet = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Sheet->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	const FVector2D Paper = GetDefault<UFlingMapSettings>()->PaperSize;
	USizeBox* PaperBox = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PaperBox->SetWidthOverride(Paper.X);
	PaperBox->SetHeightOverride(Paper.Y);
	PaperBox->AddChild(Sheet);
	UScaleBox* Fit = Tree.ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	Fit->SetStretch(EStretch::ScaleToFit);
	Fit->AddChild(PaperBox);
	FlingUIStyle::Stretch(*Root, *Fit, FAnchors(0.f, 0.f, 1.f, 1.f), SheetMargin);
	Panel = Sheet;

	Map = Tree.ConstructWidget<UFlingMapWidget>(UFlingMapWidget::StaticClass());
	FlingUIStyle::Stretch(*Sheet, *Map, FAnchors(0.f, 0.f, 1.f, 1.f));
	CloseButton = FlingUIStyle::MakeButton(Tree, S->MapCloseLabel, S->MediumFontSize);
	FlingUIStyle::Place(*Sheet, *CloseButton, FVector2D(0.5f, 1.f), FVector2D(0.5f, 0.5f), FVector2D(0.f, -CloseLift));
}

void UFlingMapScreenWidget::Open()
{
	if (Map)
	{
		Map->Refresh();
	}
	SetVisibility(ESlateVisibility::Visible);
	Tweener.Pop(Panel, GetDefault<UFlingUISettings>()->PopSeconds, 0.f, 0.7f, ESlateVisibility::SelfHitTestInvisible);
	if (CloseButton)
	{
		// So a gamepad or Enter closes it straight away.
		CloseButton->SetKeyboardFocus();
	}
}

void UFlingMapScreenWidget::Close()
{
	Tweener.Cancel(Panel);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingMapScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}
