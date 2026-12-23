#include "UI/FlingPauseWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/FlingOptionsSubsystem.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Width of the pause panel, in pixels at 1080p. */
	constexpr float PausePanelWidth = 440.f;

	/** Gap above each button, in pixels. */
	constexpr float ButtonGap = 14.f;
}

void UFlingPauseWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddDynamic(this, &UFlingPauseWidget::HandleResumeClicked);
	}
	if (MapButton)
	{
		MapButton->OnClicked.AddDynamic(this, &UFlingPauseWidget::HandleMapClicked);
	}
	if (MusicButton)
	{
		MusicButton->OnClicked.AddDynamic(this, &UFlingPauseWidget::HandleMusicClicked);
	}
	if (SoundButton)
	{
		SoundButton->OnClicked.AddDynamic(this, &UFlingPauseWidget::HandleSoundClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddDynamic(this, &UFlingPauseWidget::HandleQuitClicked);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingPauseWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Tree.RootWidget = Root;

	// Also catches clicks, so nothing behind the pause screen can be pressed.
	UImage* Backdrop = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	Backdrop->SetColorAndOpacity(S->InkColor.CopyWithNewOpacity(S->PauseShadeOpacity));
	FlingUIStyle::Stretch(*Root, *Backdrop, FAnchors(0.f, 0.f, 1.f, 1.f));

	USizeBox* Width = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Width->SetWidthOverride(PausePanelWidth);
	UBorder* PanelBorder = FlingUIStyle::MakePanel(Tree, S->PaperColor, FMargin(44.f, 24.f, 44.f, 34.f));
	Width->AddChild(PanelBorder);
	FlingUIStyle::Place(*Root, *Width, FVector2D(0.5f, 0.5f), FVector2D(0.5f, 0.5f));
	Panel = PanelBorder;

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PanelBorder->SetContent(Column);
	UTextBlock* Title = FlingUIStyle::MakeText(Tree, EFlingText::Heading, S->PauseTitle, S->HugeFontSize, S->InkColor);
	Column->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* Label = nullptr;
	ResumeButton = AddButton(*Column, S->ResumeLabel);
	MapButton = AddButton(*Column, S->MapLabel);
	MusicButton = AddButton(*Column, FText::GetEmpty(), &Label);
	MusicText = Label;
	SoundButton = AddButton(*Column, FText::GetEmpty(), &Label);
	SoundText = Label;
	QuitButton = AddButton(*Column, S->QuitLabel);
}

UButton* UFlingPauseWidget::AddButton(UVerticalBox& Column, const FText& Label, UTextBlock** OutLabel)
{
	UButton* Button = FlingUIStyle::MakeButton(*WidgetTree, Label, GetDefault<UFlingUISettings>()->MediumFontSize, OutLabel);
	UVerticalBoxSlot* ButtonSlot = Column.AddChildToVerticalBox(Button);
	ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
	ButtonSlot->SetPadding(FMargin(0.f, ButtonGap, 0.f, 0.f));
	return Button;
}

void UFlingPauseWidget::Open()
{
	RefreshSwitches();
	SetVisibility(ESlateVisibility::Visible);
	Tweener.Pop(Panel, GetDefault<UFlingUISettings>()->PopSeconds, 0.f, 0.5f, ESlateVisibility::SelfHitTestInvisible);
	if (ResumeButton)
	{
		// So a gamepad or the arrow keys can walk the buttons straight away.
		ResumeButton->SetKeyboardFocus();
	}
}

void UFlingPauseWidget::Close()
{
	Tweener.Cancel(Panel);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingPauseWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
}

void UFlingPauseWidget::RefreshSwitches()
{
	const UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this);
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	if (Options && MusicText)
	{
		MusicText->SetText(FText::Format(S->MusicFormat, Options->IsMusicOn() ? S->OnLabel : S->OffLabel));
	}
	if (Options && SoundText)
	{
		SoundText->SetText(FText::Format(S->SoundFormat, Options->IsSoundOn() ? S->OnLabel : S->OffLabel));
	}
}

void UFlingPauseWidget::PlayPress() const
{
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->ButtonFeelPreset, FVector::ZeroVector);
	}
}

void UFlingPauseWidget::HandleResumeClicked()
{
	PlayPress();
	OnResume.Broadcast();
}

void UFlingPauseWidget::HandleMusicClicked()
{
	if (UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this))
	{
		Options->ToggleMusic();
	}
	PlayPress();
	RefreshSwitches();
}

void UFlingPauseWidget::HandleSoundClicked()
{
	if (UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this))
	{
		Options->ToggleSound();
	}
	PlayPress();
	RefreshSwitches();
}

void UFlingPauseWidget::HandleQuitClicked()
{
	OnQuit.Broadcast();
}
