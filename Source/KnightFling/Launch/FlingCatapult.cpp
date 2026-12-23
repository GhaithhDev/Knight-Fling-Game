#include "Launch/FlingCatapult.h"

#include "Art/FlingModelComponent.h"
#include "Art/FlingModelNames.h"
#include "Feel/FlingDebris.h"
#include "Feel/FlingEasing.h"
#include "Feel/FlingFeelSubsystem.h"

AFlingCatapult::AFlingCatapult()
{
	PrimaryActorTick.bCanEverTick = true;

	const UFlingLaunchSettings* Settings = GetDefault<UFlingLaunchSettings>();

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BaseModel = CreateDefaultSubobject<UFlingModelComponent>(TEXT("BaseModel"));
	BaseModel->SetupAttachment(Root);

	ArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ArmPivot"));
	ArmPivot->SetupAttachment(Root);
	ArmPivot->SetRelativeLocation(FVector(0.f, 0.f, Settings->ArmPivotHeight));

	ArmModel = CreateDefaultSubobject<UFlingModelComponent>(TEXT("ArmModel"));
	ArmModel->SetupAttachment(ArmPivot);

	Cup = CreateDefaultSubobject<USceneComponent>(TEXT("Cup"));
	Cup->SetupAttachment(ArmPivot);
	// The arm model runs along +Z with the bowl open toward +X; this turns the cup so its up is out of the bowl.
	Cup->SetRelativeLocationAndRotation(Settings->CupOffset, FRotator(-90.f, 0.f, 0.f));

	AimArrow = CreateDefaultSubobject<UFlingModelComponent>(TEXT("AimArrow"));
	AimArrow->SetupAttachment(Root);
}

void AFlingCatapult::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowModels();
	ResetForAim();
}

void AFlingCatapult::BeginPlay()
{
	Super::BeginPlay();
	ShowModels();
	ResetForAim();
}

void AFlingCatapult::ShowModels()
{
	BaseModel->SetModel(FlingModels::CatapultBase, EFlingInk::Scenery);
	ArmModel->SetModel(FlingModels::CatapultArm, EFlingInk::Scenery);
	AimArrow->SetModel(FlingModels::AimArrow, EFlingInk::Interactive);
}

void AFlingCatapult::ResetForAim()
{
	const UFlingLaunchSettings* Settings = GetDefault<UFlingLaunchSettings>();
	ArmState = EArmState::Resting;
	StateSeconds = 0.f;
	Meter.Start();
	AimDegrees = Settings->StartAimDegrees;
	SetArmLean(Settings->ArmRestLeanDegrees);

	ShowAimArrow(true);
	UpdateAimArrow();
}

void AFlingCatapult::AddAim(float Axis, float DeltaSeconds)
{
	if (ArmState != EArmState::Resting)
	{
		return;
	}
	const UFlingLaunchSettings* Settings = GetDefault<UFlingLaunchSettings>();
	AimDegrees = FMath::Clamp(AimDegrees + Axis * Settings->AimDegreesPerSecond * DeltaSeconds, Settings->MinAimDegrees, Settings->MaxAimDegrees);
	UpdateAimArrow();
	ClickRatchet(FMath::FloorToInt(AimDegrees / FMath::Max(Settings->AimClickDegrees, 0.1f)), Settings->AimClickFeelPreset, 0.f);
}

void AFlingCatapult::ShowAimArrow(bool bShow)
{
	AimArrow->SetVisibility(bShow);
}

void AFlingCatapult::StartCharging()
{
	if (ArmState != EArmState::Resting)
	{
		return;
	}
	ArmState = EArmState::Charging;
	StateSeconds = 0.f;
	Meter.Start();
}

FLaunchRelease AFlingCatapult::ReleaseCharge()
{
	FLaunchRelease Release;
	Release.Meter = Meter.GetValue();
	Release.Grade = GetDefault<UFlingLaunchSettings>()->EvaluateGrade(Release.Meter);
	Release.Direction = GetAimDirection();

	ArmState = EArmState::Swinging;
	StateSeconds = 0.f;
	SwingFromLean = ArmLean;
	ShowAimArrow(false);
	return Release;
}

void AFlingCatapult::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickArm(DeltaSeconds);
}

void AFlingCatapult::TickArm(float DeltaSeconds)
{
	const UFlingLaunchSettings* Settings = GetDefault<UFlingLaunchSettings>();
	StateSeconds += DeltaSeconds;

	switch (ArmState)
	{
	case EArmState::Charging:
	{
		Meter.Tick(DeltaSeconds, Settings->MeterCyclesPerSecond);
		const float Fill = Meter.GetValue();
		ClickRatchet(FMath::FloorToInt(Fill * Settings->ChargeClicks), Settings->ChargeClickFeelPreset, Fill);
		const float Tremble = FMath::Sin(StateSeconds * Settings->WindupTrembleHz * 2.f * PI) * Settings->WindupTrembleDegrees * Fill;
		SetArmLean(FMath::Lerp(Settings->ArmRestLeanDegrees, Settings->ArmWindupLeanDegrees, Fill) + Tremble);
		UpdateAimArrow();
		break;
	}
	case EArmState::Swinging:
	{
		// Accelerates into the release like a real throwing arm.
		const float Alpha = FMath::Min(StateSeconds / Settings->ArmSwingSeconds, 1.f);
		SetArmLean(FMath::Lerp(SwingFromLean, Settings->ArmReleaseLeanDegrees, FlingEasing::Evaluate(EFlingEase::QuadIn, Alpha)));
		if (Alpha >= 1.f)
		{
			FinishSwing();
		}
		break;
	}
	case EArmState::Returning:
	{
		const float Alpha = FMath::Min(StateSeconds / Settings->ArmReturnSeconds, 1.f);
		SetArmLean(FMath::Lerp(Settings->ArmReleaseLeanDegrees, Settings->ArmRestLeanDegrees, FlingEasing::Evaluate(EFlingEase::BackOut, Alpha)));
		if (Alpha >= 1.f)
		{
			ArmState = EArmState::Resting;
		}
		break;
	}
	default:
		break;
	}
}

void AFlingCatapult::ClickRatchet(int32 Step, FName FeelPreset, float Intensity)
{
	if (Step == RatchetStep)
	{
		return;
	}
	RatchetStep = Step;
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(FeelPreset, Cup->GetComponentLocation(), Intensity);
	}
}

void AFlingCatapult::FinishSwing()
{
	const UFlingLaunchSettings* Settings = GetDefault<UFlingLaunchSettings>();
	ArmState = EArmState::Returning;
	StateSeconds = 0.f;
	AFlingDebris::SpawnBurst(GetWorld(), Settings->LaunchBurst, Cup->GetComponentLocation(), Settings->LaunchBurstColor, 1.f, GetAimDirection());
	OnArmReleased.Broadcast();
}

void AFlingCatapult::SetArmLean(float Degrees)
{
	ArmLean = Degrees;
	ArmPivot->SetRelativeRotation(FRotator(ArmLean, 0.f, 0.f));
}

void AFlingCatapult::UpdateAimArrow()
{
	const FVector2D& ScaleRange = GetDefault<UFlingLaunchSettings>()->AimArrowScaleRange;
	const float Fill = ArmState == EArmState::Charging ? Meter.GetValue() : 0.f;
	// Starts a little ahead of the knight, so from behind it rises past his helmet toward where he will go.
	const float Gap = GetDefault<UFlingLaunchSettings>()->AimArrowGap;
	AimArrow->SetWorldLocationAndRotation(Cup->GetComponentLocation() + GetAimDirection() * Gap, FRotator(AimDegrees, 0.f, 0.f));
	AimArrow->SetRelativeScale3D(FVector(FMath::Lerp(ScaleRange.X, ScaleRange.Y, Fill), 1.f, 1.f));
}

FVector AFlingCatapult::GetAimDirection() const
{
	return FRotator(AimDegrees, 0.f, 0.f).Vector();
}
