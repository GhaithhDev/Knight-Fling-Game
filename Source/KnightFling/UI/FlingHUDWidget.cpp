#include "UI/FlingHUDWidget.h"

#include "Art/FlingArtSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/FlingGameState.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Settings/FlingKnightSettings.h"
#include "Settings/FlingLaunchSettings.h"
#include "Settings/FlingMapSettings.h"
#include "Settings/FlingTrackSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingAbilityWidget.h"
#include "UI/FlingComboWidget.h"
#include "UI/FlingMinimapWidget.h"
#include "UI/FlingPowerMeterWidget.h"
#include "UI/FlingUIStyle.h"

namespace
{
	/** Gap kept between the HUD and the screen edges, in pixels at 1080p. */
	constexpr float EdgeMargin = 40.f;

	/** The plaques keep one width, so they don't jitter as the numbers change. In pixels at 1080p. */
	constexpr float GoldPlaqueWidth = 200.f;
	constexpr float DistancePlaqueWidth = 220.f;
	constexpr float CoinSize = 44.f;

	/** A small inked piece of paper with Content on it. */
	USizeBox* MakePlaque(UWidgetTree& Tree, UWidget& Content, float Width)
	{
		UBorder* Paper = FlingUIStyle::MakePanel(Tree, GetDefault<UFlingUISettings>()->PaperColor, FMargin(16.f, 4.f));
		Paper->SetContent(&Content);
		USizeBox* Plaque = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Plaque->SetWidthOverride(Width);
		Plaque->AddChild(Paper);
		return Plaque;
	}

	FText MetersText(int32 Meters)
	{
		return FText::Format(NSLOCTEXT("Fling", "Meters", "{0} m"), FText::AsNumber(Meters));
	}
}

void UFlingHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
}

void UFlingHUDWidget::BuildDefaultLayout()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UWidgetTree& Tree = *WidgetTree;

	UCanvasPanel* Root = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Tree.RootWidget = Root;

	// Run info: one full-screen canvas so it can hide as a group.
	UCanvasPanel* RunCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	FlingUIStyle::Stretch(*Root, *RunCanvas, FAnchors(0.f, 0.f, 1.f, 1.f));
	RunInfo = RunCanvas;

	DistanceText = FlingUIStyle::MakeText(Tree, EFlingText::Heading, MetersText(0), S->LargeFontSize, S->InkColor);
	BestText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::GetEmpty(), S->SmallFontSize, S->MutedTextColor);
	UVerticalBox* DistanceColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DistanceColumn->AddChildToVerticalBox(DistanceText);
	DistanceColumn->AddChildToVerticalBox(BestText);
	USizeBox* DistancePlaque = MakePlaque(Tree, *DistanceColumn, DistancePlaqueWidth);
	FlingUIStyle::Place(*RunCanvas, *DistancePlaque, FVector2D(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, EdgeMargin * 0.7f));

	UHorizontalBox* GoldRow = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UImage* Coin = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	if (UFlingArtSubsystem* Art = GetWorld()->GetSubsystem<UFlingArtSubsystem>())
	{
		FSlateBrush CoinPicture = Art->GetPicture(TEXT("Coin"));
		CoinPicture.ImageSize = FVector2f(CoinSize, CoinSize);
		Coin->SetBrush(CoinPicture);
	}
	CoinText = FlingUIStyle::MakeText(Tree, EFlingText::Body, FText::AsNumber(0), S->LargeFontSize, S->InkColor);
	GoldRow->AddChildToHorizontalBox(Coin)->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* CoinSlot = GoldRow->AddChildToHorizontalBox(CoinText);
	CoinSlot->SetVerticalAlignment(VAlign_Center);
	CoinSlot->SetHorizontalAlignment(HAlign_Center);
	CoinSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	USizeBox* GoldPlaque = MakePlaque(Tree, *GoldRow, GoldPlaqueWidth);
	FlingUIStyle::Place(*RunCanvas, *GoldPlaque, FVector2D(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(EdgeMargin, EdgeMargin * 0.7f));

	const float DialSize = GetDefault<UFlingMapSettings>()->MinimapSize;
	Minimap = Tree.ConstructWidget<UFlingMinimapWidget>(UFlingMinimapWidget::StaticClass());
	Minimap->SetVisibility(ESlateVisibility::HitTestInvisible);
	USizeBox* Dial = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Dial->SetWidthOverride(DialSize);
	Dial->SetHeightOverride(DialSize);
	Dial->AddChild(Minimap);
	UVerticalBox* DialColumn = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DialColumn->AddChildToVerticalBox(Dial);
	DialColumn->AddChildToVerticalBox(FlingUIStyle::MakeText(Tree, EFlingText::SceneBody, S->MapHint, S->SmallFontSize, S->InkColor));
	FlingUIStyle::Place(*RunCanvas, *DialColumn, FVector2D(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-EdgeMargin * 0.7f, EdgeMargin * 0.6f));

	DashAbility = Tree.ConstructWidget<UFlingAbilityWidget>(UFlingAbilityWidget::StaticClass());
	DashAbility->SetLabel(S->DashLabel);
	FlingUIStyle::Place(*RunCanvas, *DashAbility, FVector2D(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(EdgeMargin, -EdgeMargin));
	SlamAbility = Tree.ConstructWidget<UFlingAbilityWidget>(UFlingAbilityWidget::StaticClass());
	SlamAbility->SetLabel(S->SlamLabel);
	FlingUIStyle::Place(*RunCanvas, *SlamAbility, FVector2D(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-EdgeMargin, -EdgeMargin));
	ShowAbilities(false);

	Combo = Tree.ConstructWidget<UFlingComboWidget>(UFlingComboWidget::StaticClass());
	FlingUIStyle::Place(*RunCanvas, *Combo, FVector2D(0.84f, 0.34f), FVector2D(0.5f, 0.f));

	// Moments: grade and zone names, in the upper third so the landing stays clear.
	GradeText = FlingUIStyle::MakeText(Tree, EFlingText::SceneHeading, FText::GetEmpty(), S->HugeFontSize + 16, S->InkColor);
	FlingUIStyle::Place(*Root, *GradeText, FVector2D(0.5f, 0.24f), FVector2D(0.5f, 0.5f));
	GradeText->SetVisibility(ESlateVisibility::Collapsed);

	ZoneText = FlingUIStyle::MakeText(Tree, EFlingText::SceneHeading, FText::GetEmpty(), S->HugeFontSize, S->AccentColor);
	FlingUIStyle::Place(*Root, *ZoneText, FVector2D(0.5f, 0.2f), FVector2D(0.5f, 0.5f));
	ZoneText->SetVisibility(ESlateVisibility::Collapsed);

	// Bottom: gauge above the prompt.
	PowerMeter = Tree.ConstructWidget<UFlingPowerMeterWidget>(UFlingPowerMeterWidget::StaticClass());
	FlingUIStyle::Place(*Root, *PowerMeter, FVector2D(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -EdgeMargin - 62.f));
	PowerMeter->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	PowerMeter->SetVisibility(ESlateVisibility::Collapsed);

	PromptText = FlingUIStyle::MakeText(Tree, EFlingText::SceneBody, FText::GetEmpty(), S->MediumFontSize, S->InkColor);
	FlingUIStyle::Place(*Root, *PromptText, FVector2D(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -EdgeMargin));
	PromptText->SetVisibility(ESlateVisibility::Collapsed);

	PopupLayer = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	FlingUIStyle::Stretch(*Root, *PopupLayer, FAnchors(0.f, 0.f, 1.f, 1.f));
	PopupLayer->SetVisibility(ESlateVisibility::HitTestInvisible);

	FadeImage = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	FadeImage->SetColorAndOpacity(S->InkColor);
	FlingUIStyle::Stretch(*Root, *FadeImage, FAnchors(0.f, 0.f, 1.f, 1.f));
	FadeImage->SetRenderOpacity(0.f);
	FadeImage->SetVisibility(ESlateVisibility::Collapsed);
}

void UFlingHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (AFlingGameState* State = GetFlingState())
	{
		State->OnPhaseChanged.AddDynamic(this, &UFlingHUDWidget::HandlePhaseChanged);
		State->OnLaunchGraded.AddDynamic(this, &UFlingHUDWidget::HandleLaunchGraded);
		State->OnZoneEntered.AddDynamic(this, &UFlingHUDWidget::HandleZoneEntered);
		State->OnCoinsGained.AddDynamic(this, &UFlingHUDWidget::HandleCoinsGained);
		State->OnChargesChanged.AddDynamic(this, &UFlingHUDWidget::HandleChargesChanged);
		State->OnComboChanged.AddDynamic(this, &UFlingHUDWidget::HandleComboChanged);
		State->OnSmash.AddDynamic(this, &UFlingHUDWidget::HandleSmash);
		State->OnBestPassed.AddDynamic(this, &UFlingHUDWidget::HandleBestPassed);
		State->OnJunctionFound.AddDynamic(this, &UFlingHUDWidget::HandleJunctionFound);
		HandleChargesChanged(State->GetCharges(), State->GetMaxCharges());
		HandlePhaseChanged(State->GetPhase(), EFlingPhase::None);
	}
}

void UFlingHUDWidget::NativeDestruct()
{
	if (AFlingGameState* State = GetFlingState())
	{
		State->OnPhaseChanged.RemoveAll(this);
		State->OnLaunchGraded.RemoveAll(this);
		State->OnZoneEntered.RemoveAll(this);
		State->OnCoinsGained.RemoveAll(this);
		State->OnChargesChanged.RemoveAll(this);
		State->OnComboChanged.RemoveAll(this);
		State->OnSmash.RemoveAll(this);
		State->OnBestPassed.RemoveAll(this);
		State->OnJunctionFound.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UFlingHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Tweener.Tick(InDeltaTime);
	RefreshRunInfo();

	const AFlingGameState* State = GetFlingState();
	if (PowerMeter && State && (State->GetPhase() == EFlingPhase::Charging || State->GetPhase() == EFlingPhase::Launching))
	{
		PowerMeter->SetValue(State->GetMeterValue());
	}
	if (Combo && State)
	{
		Combo->SetTimeShare(State->GetComboTimeShare());
	}
}

void UFlingHUDWidget::RefreshRunInfo()
{
	const AFlingGameState* State = GetFlingState();
	if (!State)
	{
		return;
	}
	const int32 Distance = FMath::FloorToInt(State->GetRunStats().DistanceMeters);
	if (DistanceText && Distance != ShownDistance)
	{
		ShownDistance = Distance;
		DistanceText->SetText(MetersText(Distance));
	}
	const int32 Coins = State->GetRunStats().CoinsCollected;
	if (CoinText && Coins != ShownCoins)
	{
		ShownCoins = Coins;
		CoinText->SetText(FText::AsNumber(Coins));
	}
}

void UFlingHUDWidget::HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();

	const bool bInRun = NewPhase != EFlingPhase::Results && NewPhase != EFlingPhase::Shop && NewPhase != EFlingPhase::None;
	if (RunInfo)
	{
		RunInfo->SetVisibility(bInRun ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	switch (NewPhase)
	{
	case EFlingPhase::Aiming:
		if (BestText)
		{
			const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
			const int32 Best = Progress ? FMath::FloorToInt(Progress->GetBestDistance(GetFlingState()->GetRunStats().RoadId)) : 0;
			BestText->SetText(Best > 0 ? FText::Format(NSLOCTEXT("Fling", "Best", "Best {0}"), MetersText(Best)) : FText::GetEmpty());
			BestText->SetVisibility(Best > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		ShowPrompt(S->AimPrompt);
		ShowAbilities(false);
		break;
	case EFlingPhase::Charging:
		ShowPrompt(S->ChargePrompt);
		Tweener.Pop(PowerMeter, S->PopSeconds);
		break;
	case EFlingPhase::Launching:
		HidePrompt();
		Tweener.Exit(PowerMeter, S->ExitSeconds);
		break;
	case EFlingPhase::Flying:
		ShowAbilities(true);
		ShowFlightHint();
		break;
	default:
		HidePrompt();
		ShowAbilities(false);
		break;
	}
}

void UFlingHUDWidget::ShowAbilities(bool bShow)
{
	const AFlingGameState* State = GetFlingState();
	const bool bHasAny = bShow && State && State->GetMaxCharges() > 0;
	for (UFlingAbilityWidget* Ability : { DashAbility.Get(), SlamAbility.Get() })
	{
		if (Ability)
		{
			Ability->SetVisibility(bHasAny ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UFlingHUDWidget::ShowPrompt(const FText& Prompt)
{
	if (!PromptText)
	{
		return;
	}
	PromptText->SetText(Prompt);
	Tweener.Pop(PromptText, GetDefault<UFlingUISettings>()->PopSeconds, 0.f, 0.5f);
}

void UFlingHUDWidget::HidePrompt()
{
	if (PromptText && PromptText->GetVisibility() != ESlateVisibility::Collapsed)
	{
		Tweener.Exit(PromptText, GetDefault<UFlingUISettings>()->ExitSeconds);
	}
}

void UFlingHUDWidget::ShowFlightHint()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	if (!PromptText || !Progress || Progress->GetRunsCompleted() >= S->FlightHintRuns || !GetDefault<UFlingKnightSettings>()->bSteeringEnabled)
	{
		return;
	}
	PromptText->SetText(S->FlightPrompt);
	Tweener.PopHoldExit(PromptText, S->PopSeconds, S->FlightHintSeconds, S->ExitSeconds, 0.5f);
}

void UFlingHUDWidget::HandleLaunchGraded(const FLaunchGrade& Grade)
{
	// Better grades pop bigger: PERFECT lands with the most overshoot.
	ShowMoment(Grade.Label, Grade.Color, Grade.SpeedMultiplier > 1.2f ? 0.f : 0.5f);
}

void UFlingHUDWidget::HandleBestPassed()
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	ShowMoment(S->NewBestLabel, S->AccentColor, 0.f);
}

void UFlingHUDWidget::HandleJunctionFound(FName JunctionId)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	ShowMoment(S->JunctionFoundLabel, S->GoldColor, 0.f);
}

void UFlingHUDWidget::HandleComboChanged(int32 Count, int32 Multiplier)
{
	if (Combo)
	{
		Combo->ShowCombo(Count, Multiplier);
	}
}

void UFlingHUDWidget::HandleSmash(FVector WorldLocation)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	SpawnPopup(S->SmashLabel, S->AccentColor, WorldLocation, FVector2D(-S->PopupSideOffset, -S->PopupSideOffset * 0.5f));
}

void UFlingHUDWidget::ShowMoment(const FText& Text, const FLinearColor& Color, float FromScale)
{
	if (!GradeText)
	{
		return;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	GradeText->SetText(Text);
	GradeText->SetColorAndOpacity(FSlateColor(Color));
	Tweener.PopHoldExit(GradeText, S->PopSeconds, S->GradeHoldSeconds, S->ExitSeconds, FromScale);
}

void UFlingHUDWidget::HandleZoneEntered(int32 ZoneIndex)
{
	if (!ZoneText)
	{
		return;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	ZoneText->SetText(GetDefault<UFlingTrackSettings>()->GetZone(ZoneIndex).DisplayName);
	Tweener.PopHoldExit(ZoneText, S->PopSeconds, S->BannerHoldSeconds, S->ExitSeconds, 0.5f);
}

void UFlingHUDWidget::HandleCoinsGained(int32 Amount, FVector WorldLocation)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	RefreshRunInfo();
	Tweener.Punch(CoinText, S->CounterPunch, S->PopSeconds);
	SpawnCoinPopup(Amount, WorldLocation);
}

void UFlingHUDWidget::SpawnCoinPopup(int32 Amount, const FVector& WorldLocation)
{
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	const double Now = FPlatformTime::Seconds();
	const auto PlusText = [](int32 Total) { return FText::Format(NSLOCTEXT("Fling", "PlusCoins", "+{0}"), FText::AsNumber(Total)); };

	// A line of coins adds up in one popup instead of stacking a column of "+1" over the knight.
	if (OpenCoinPopup.IsValid() && Now < OpenCoinPopupUntil)
	{
		OpenCoinPopupTotal += Amount;
		OpenCoinPopup->SetText(PlusText(OpenCoinPopupTotal));
		Tweener.Punch(OpenCoinPopup.Get(), S->CounterPunch, S->PopSeconds);
		return;
	}
	OpenCoinPopupTotal = Amount;
	OpenCoinPopupUntil = Now + S->CoinPopupGatherSeconds;
	OpenCoinPopup = SpawnPopup(PlusText(Amount), S->GoldColor, WorldLocation, FVector2D(S->PopupSideOffset, 0.f));
}

UTextBlock* UFlingHUDWidget::SpawnPopup(const FText& Text, const FLinearColor& Color, const FVector& WorldLocation, const FVector2D& ScreenOffset)
{
	APlayerController* Player = GetOwningPlayer();
	FVector2D ScreenPosition;
	if (!PopupLayer || !Player || !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Player, WorldLocation, ScreenPosition, false))
	{
		return nullptr;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	UTextBlock* Popup = FlingUIStyle::MakeText(*WidgetTree, EFlingText::SceneBody, Text, S->LargeFontSize, Color);
	FlingUIStyle::Place(*PopupLayer, *Popup, FVector2D(0.f, 0.f), FVector2D(0.5f, 0.5f), ScreenPosition + ScreenOffset);

	// Fully visible at once (no fade in): it grows, rises, then fades out over its last 40%.
	Popup->SetVisibility(ESlateVisibility::HitTestInvisible);
	Tweener.To(Popup, EWidgetTweenChannel::Scale, 0.5f, 1.f, S->PopSeconds, EFlingEase::BackOut);
	Tweener.To(Popup, EWidgetTweenChannel::OffsetY, 0.f, -S->CoinPopupRise, S->CoinPopupSeconds, EFlingEase::QuadOut);
	TWeakObjectPtr<UTextBlock> WeakPopup(Popup);
	Tweener.To(Popup, EWidgetTweenChannel::Opacity, 1.f, 0.f, S->CoinPopupSeconds * 0.4f, EFlingEase::QuadIn, S->CoinPopupSeconds * 0.6f,
		[WeakPopup]()
		{
			if (WeakPopup.IsValid())
			{
				WeakPopup->RemoveFromParent();
			}
		});
	return Popup;
}

void UFlingHUDWidget::HandleChargesChanged(int32 Charges, int32 MaxCharges)
{
	for (UFlingAbilityWidget* Ability : { DashAbility.Get(), SlamAbility.Get() })
	{
		if (Ability)
		{
			Ability->SetCharges(Charges, MaxCharges);
		}
	}
}

void UFlingHUDWidget::PlayTransition(TFunction<void()> OnCovered, TFunction<void()> OnDone)
{
	if (!FadeImage)
	{
		if (OnCovered) { OnCovered(); }
		if (OnDone) { OnDone(); }
		return;
	}
	const UFlingUISettings* S = GetDefault<UFlingUISettings>();
	FadeImage->SetVisibility(ESlateVisibility::Visible);

	TWeakObjectPtr<UFlingHUDWidget> WeakThis(this);
	Tweener.To(FadeImage, EWidgetTweenChannel::Opacity, 0.f, 1.f, S->TransitionSeconds, EFlingEase::QuadIn, 0.f,
		[WeakThis, OnCovered = MoveTemp(OnCovered), OnDone = MoveTemp(OnDone)]() mutable
		{
			if (!WeakThis.IsValid())
			{
				return;
			}
			if (OnCovered)
			{
				OnCovered();
			}
			const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
			UImage* Fade = WeakThis->FadeImage;
			WeakThis->Tweener.To(Fade, EWidgetTweenChannel::Opacity, 1.f, 0.f, Settings->TransitionSeconds, EFlingEase::QuadOut, Settings->TransitionHoldSeconds,
				[WeakThis, OnDone = MoveTemp(OnDone)]()
				{
					if (WeakThis.IsValid() && WeakThis->FadeImage)
					{
						WeakThis->FadeImage->SetVisibility(ESlateVisibility::Collapsed);
					}
					if (OnDone)
					{
						OnDone();
					}
				});
		});
}

AFlingGameState* UFlingHUDWidget::GetFlingState() const
{
	return GetWorld() ? GetWorld()->GetGameState<AFlingGameState>() : nullptr;
}
