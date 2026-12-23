#include "Core/FlingPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Core/FlingGameMode.h"
#include "Core/FlingGameState.h"
#include "Core/FlingOptionsSubsystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Feel/FlingFeelSubsystem.h"
#include "InputActionValue.h"
#include "Kismet/KismetSystemLibrary.h"
#include "KnightFling.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingHUDWidget.h"
#include "UI/FlingMapScreenWidget.h"
#include "UI/FlingPauseWidget.h"
#include "UI/FlingResultsWidget.h"
#include "UI/FlingShopWidget.h"

namespace
{
	/** Draw order: the HUD's fade must cover the menus, so it sits on top. */
	constexpr int32 MenuZOrder = 10;
	constexpr int32 HUDZOrder = 20;
	constexpr int32 PauseZOrder = 30;
	constexpr int32 MapZOrder = 40;

	template <typename T>
	T* CreateScreen(APlayerController& Owner, const TSoftClassPtr<T>& ClassPath, int32 ZOrder)
	{
		UClass* Class = ClassPath.LoadSynchronous();
		if (!Class)
		{
			Class = T::StaticClass();
		}
		T* Widget = CreateWidget<T>(&Owner, Class);
		if (Widget)
		{
			Widget->AddToViewport(ZOrder);
		}
		return Widget;
	}
}

void AFlingPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		InputSubsystem->AddMappingContext(InputActions.Context, 0);
	}

	CreateScreens();
	if (AFlingGameState* State = GetFlingState())
	{
		State->OnPhaseChanged.AddDynamic(this, &AFlingPlayerController::HandlePhaseChanged);
		HandlePhaseChanged(State->GetPhase(), EFlingPhase::None);
	}
}

void AFlingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Built here rather than in BeginPlay because input binds before BeginPlay runs.
	InputActions = FlingInputBuilder::Build(*this);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		UE_LOG(LogFling, Error, TEXT("Enhanced Input is not the default input component; check Config/DefaultInput.ini."));
		return;
	}
	Input->BindAction(InputActions.Primary, ETriggerEvent::Started, this, &AFlingPlayerController::HandlePrimary);
	Input->BindAction(InputActions.Slam, ETriggerEvent::Started, this, &AFlingPlayerController::HandleSlam);
	Input->BindAction(InputActions.Aim, ETriggerEvent::Triggered, this, &AFlingPlayerController::HandleAim);
	Input->BindAction(InputActions.Steer, ETriggerEvent::Triggered, this, &AFlingPlayerController::HandleSteer);
	// Letting go sends one last 0, so the knight straightens up.
	Input->BindAction(InputActions.Steer, ETriggerEvent::Completed, this, &AFlingPlayerController::HandleSteer);
	Input->BindAction(InputActions.Music, ETriggerEvent::Started, this, &AFlingPlayerController::HandleMusic);
	Input->BindAction(InputActions.Pause, ETriggerEvent::Started, this, &AFlingPlayerController::HandlePause);
	Input->BindAction(InputActions.Map, ETriggerEvent::Started, this, &AFlingPlayerController::HandleMap);
}

void AFlingPlayerController::CreateScreens()
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	Results = CreateScreen<UFlingResultsWidget>(*this, Settings->ResultsWidgetClass, MenuZOrder);
	Shop = CreateScreen<UFlingShopWidget>(*this, Settings->ShopWidgetClass, MenuZOrder);
	HUD = CreateScreen<UFlingHUDWidget>(*this, Settings->HUDWidgetClass, HUDZOrder);
	PauseScreen = CreateScreen<UFlingPauseWidget>(*this, Settings->PauseWidgetClass, PauseZOrder);
	MapScreen = CreateScreen<UFlingMapScreenWidget>(*this, Settings->MapScreenWidgetClass, MapZOrder);

	if (Results)
	{
		Results->OnContinue.AddDynamic(this, &AFlingPlayerController::HandleResultsContinue);
	}
	if (Shop)
	{
		Shop->OnFling.AddDynamic(this, &AFlingPlayerController::HandleShopFling);
	}
	if (PauseScreen)
	{
		PauseScreen->OnResume.AddDynamic(this, &AFlingPlayerController::HandleResume);
		PauseScreen->OnQuit.AddDynamic(this, &AFlingPlayerController::HandleQuit);
	}
	for (UFlingMenuWidget* Menu : { static_cast<UFlingMenuWidget*>(Results), static_cast<UFlingMenuWidget*>(Shop),
		static_cast<UFlingMenuWidget*>(PauseScreen), static_cast<UFlingMenuWidget*>(MapScreen) })
	{
		if (Menu)
		{
			Menu->OnMap.AddDynamic(this, &AFlingPlayerController::ToggleMap);
		}
	}
}

void AFlingPlayerController::HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase)
{
	const AFlingGameState* State = GetFlingState();
	if (Results)
	{
		if (NewPhase == EFlingPhase::Results && State)
		{
			Results->ShowResults(State->GetRunStats(), State->GetLastReward());
		}
		else if (OldPhase == EFlingPhase::Results)
		{
			Results->Hide();
		}
	}
	if (Shop)
	{
		if (NewPhase == EFlingPhase::Shop)
		{
			Shop->Open();
		}
		else if (OldPhase == EFlingPhase::Shop)
		{
			Shop->Close();
		}
	}
	ApplyScreens();
}

bool AFlingPlayerController::IsBetweenRuns() const
{
	const AFlingGameState* State = GetFlingState();
	return State && (State->GetPhase() == EFlingPhase::Results || State->GetPhase() == EFlingPhase::Shop);
}

void AFlingPlayerController::ApplyScreens()
{
	// Between runs nothing moves, so the map can lie over the workshop without stopping the music.
	SetPause(bPauseOpen || (bMapOpen && !IsBetweenRuns()));

	const bool bMenuOpen = bPauseOpen || bMapOpen || IsBetweenRuns();
	SetShowMouseCursor(bMenuOpen);
	if (bMenuOpen)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AFlingPlayerController::HandlePrimary(const FInputActionValue& Value)
{
	const AFlingGameState* State = GetFlingState();
	if (bTransitioning || bMapOpen || !State)
	{
		return;
	}
	switch (State->GetPhase())
	{
	case EFlingPhase::Results:
		if (Results)
		{
			Results->AdvanceOrSkip();
		}
		break;
	case EFlingPhase::Shop:
		StartNextRun();
		break;
	default:
		if (AFlingGameMode* Mode = GetFlingMode())
		{
			Mode->HandlePrimaryInput();
		}
		break;
	}
}

void AFlingPlayerController::HandleSlam(const FInputActionValue& Value)
{
	if (AFlingGameMode* Mode = GetFlingMode(); Mode && !bTransitioning)
	{
		Mode->HandleSlamInput();
	}
}

void AFlingPlayerController::HandleAim(const FInputActionValue& Value)
{
	if (AFlingGameMode* Mode = GetFlingMode(); Mode && !bTransitioning)
	{
		Mode->HandleAimInput(Value.Get<float>());
	}
}

void AFlingPlayerController::HandleSteer(const FInputActionValue& Value)
{
	if (AFlingGameMode* Mode = GetFlingMode())
	{
		Mode->HandleSteerInput(Value.Get<float>());
	}
}

void AFlingPlayerController::HandleMusic(const FInputActionValue& Value)
{
	if (UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this))
	{
		Options->ToggleMusic();
	}
}

void AFlingPlayerController::HandlePause(const FInputActionValue& Value)
{
	// The key that backs out of a screen closes the map first.
	if (bMapOpen)
	{
		SetMapOpen(false);
	}
	// Not during the fade: it would freeze half way with the screen covered.
	else if (!bTransitioning)
	{
		SetPauseOpen(!bPauseOpen);
	}
}

void AFlingPlayerController::HandleMap(const FInputActionValue& Value)
{
	ToggleMap();
}

void AFlingPlayerController::ToggleMap()
{
	if (!bTransitioning)
	{
		SetMapOpen(!bMapOpen);
	}
}

void AFlingPlayerController::HandleResume()
{
	SetPauseOpen(false);
}

void AFlingPlayerController::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AFlingPlayerController::SetPauseOpen(bool bOpen)
{
	if (!PauseScreen || bPauseOpen == bOpen)
	{
		return;
	}
	bPauseOpen = bOpen;
	ApplyScreens();
	if (bOpen)
	{
		PauseScreen->Open();
	}
	else
	{
		PauseScreen->Close();
	}
}

void AFlingPlayerController::SetMapOpen(bool bOpen)
{
	if (!MapScreen || bMapOpen == bOpen)
	{
		return;
	}
	bMapOpen = bOpen;
	ApplyScreens();
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->MapFeelPreset, FVector::ZeroVector);
	}
	if (bOpen)
	{
		MapScreen->Open();
	}
	else
	{
		MapScreen->Close();
	}
}

void AFlingPlayerController::HandleResultsContinue()
{
	CoverAndDo(EFlingPhase::Results, &AFlingGameMode::OpenShop);
}

void AFlingPlayerController::HandleShopFling()
{
	StartNextRun();
}

void AFlingPlayerController::StartNextRun()
{
	CoverAndDo(EFlingPhase::Shop, &AFlingGameMode::StartNewRun);
}

void AFlingPlayerController::CoverAndDo(EFlingPhase FromPhase, void (AFlingGameMode::*Step)())
{
	const AFlingGameState* State = GetFlingState();
	if (bTransitioning || !HUD || !State || State->GetPhase() != FromPhase)
	{
		return;
	}
	bTransitioning = true;
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingUISettings>()->ButtonFeelPreset, FVector::ZeroVector);
	}

	// The scene changes while the screen is covered, then opens on the new view.
	TWeakObjectPtr<AFlingPlayerController> WeakThis(this);
	HUD->PlayTransition(
		[WeakThis, FromPhase, Step]()
		{
			if (!WeakThis.IsValid())
			{
				return;
			}
			const AFlingGameState* CoveredState = WeakThis->GetFlingState();
			AFlingGameMode* Mode = WeakThis->GetFlingMode();
			if (Mode && CoveredState && CoveredState->GetPhase() == FromPhase)
			{
				(Mode->*Step)();
			}
		},
		[WeakThis]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->bTransitioning = false;
			}
		});
}

void AFlingPlayerController::FlingResetProgress()
{
	if (UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this))
	{
		Progress->ResetProgress();
	}
}

void AFlingPlayerController::FlingAddCoins(int32 Amount)
{
	if (UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this))
	{
		Progress->GrantCoins(Amount);
	}
}

AFlingGameMode* AFlingPlayerController::GetFlingMode() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<AFlingGameMode>() : nullptr;
}

AFlingGameState* AFlingPlayerController::GetFlingState() const
{
	return GetWorld() ? GetWorld()->GetGameState<AFlingGameState>() : nullptr;
}
