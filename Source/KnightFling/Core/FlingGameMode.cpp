#include "Core/FlingGameMode.h"

#include "Audio/FlingSoundscape.h"
#include "Camera/FlingCameraRig.h"
#include "Core/FlingGameState.h"
#include "Core/FlingPlayerController.h"
#include "Core/FlingUnits.h"
#include "EngineUtils.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Knight/FlingKnight.h"
#include "KnightFling.h"
#include "Launch/FlingCatapult.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingLaunchSettings.h"
#include "Settings/FlingProgressSettings.h"
#include "Settings/FlingRoadSettings.h"
#include "Settings/FlingTrackSettings.h"
#include "Settings/FlingUISettings.h"
#include "TimerManager.h"
#include "Track/FlingEnvironment.h"
#include "Track/FlingObstacle.h"
#include "Track/FlingTrack.h"

AFlingGameMode::AFlingGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	GameStateClass = AFlingGameState::StaticClass();
	PlayerControllerClass = AFlingPlayerController::StaticClass();
	DefaultPawnClass = nullptr;

	CatapultClass = AFlingCatapult::StaticClass();
	KnightClass = AFlingKnight::StaticClass();
	TrackClass = AFlingTrack::StaticClass();
	CameraRigClass = AFlingCameraRig::StaticClass();
	EnvironmentClass = AFlingEnvironment::StaticClass();
	SoundscapeClass = AFlingSoundscape::StaticClass();
}

void AFlingGameMode::BeginPlay()
{
	Super::BeginPlay();
	FindRunActors();
	StartNewRun();
}

template <typename T>
T* AFlingGameMode::FindOrSpawn(TSubclassOf<T> Class)
{
	for (TActorIterator<T> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	if (!Class)
	{
		return nullptr;
	}
	UE_LOG(LogFling, Warning, TEXT("This level has no %s, so a default one was added. Place one in the map."), *Class->GetName());
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return GetWorld()->SpawnActor<T>(Class, FTransform::Identity, Params);
}

void AFlingGameMode::FindRunActors()
{
	FindOrSpawn<AFlingEnvironment>(EnvironmentClass);
	Track = FindOrSpawn<AFlingTrack>(TrackClass);
	Catapult = FindOrSpawn<AFlingCatapult>(CatapultClass);
	Knight = FindOrSpawn<AFlingKnight>(KnightClass);
	CameraRig = FindOrSpawn<AFlingCameraRig>(CameraRigClass);
	AFlingSoundscape* Soundscape = FindOrSpawn<AFlingSoundscape>(SoundscapeClass);
	check(Soundscape && Track && Catapult && Knight && CameraRig);

	Soundscape->SetWindSource(Knight);
	Catapult->OnArmReleased.AddDynamic(this, &AFlingGameMode::HandleArmReleased);
	Knight->OnObstacleHit.AddDynamic(this, &AFlingGameMode::HandleObstacleHit);
	Knight->OnChargesChanged.AddDynamic(this, &AFlingGameMode::HandleChargesChanged);
	ViewThroughCameraRig();
}

void AFlingGameMode::ViewThroughCameraRig()
{
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		Player->bAutoManageActiveCameraTarget = false;
		Player->SetViewTarget(CameraRig);
	}
}

void AFlingGameMode::StartNewRun()
{
	++RunSerial;
	GetWorldTimerManager().ClearTimer(ResultsTimer);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->ResetFeel();
	}

	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	const int32 MaxCharges = FMath::RoundToInt(Progress->GetStat(EFlingStat::AbilityCharges));

	AFlingGameState* State = GetFlingState();
	const FName RoadId = BuildRoute();
	State->ResetRun(MaxCharges, RoadId);
	Combo = FFlingCombo();
	BestToPassMeters = Progress->GetBestDistance(RoadId);

	Track->ResetForRun();
	Track->SetBestMarker(BestToPassMeters);
	Catapult->ResetForAim();
	Knight->AttachToCup(Catapult->GetCup());
	CameraRig->FrameCatapult(Catapult);
	ViewThroughCameraRig();

	State->SetPhase(EFlingPhase::Aiming);
}

FName AFlingGameMode::BuildRoute()
{
	UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	Roads->BuildRoute(UFlingProgressSubsystem::Get(this)->GetRoadPicks());
	const AFlingRoad* Last = Roads->GetRoute().GetLastRoad();
	return Last && !Last->IsMainRoad() ? Last->GetRoadId() : NAME_None;
}

void AFlingGameMode::HandlePrimaryInput()
{
	switch (GetPhase())
	{
	case EFlingPhase::Aiming:
		BeginCharging();
		break;
	case EFlingPhase::Charging:
		ReleaseCharge();
		break;
	case EFlingPhase::Flying:
		Knight->TryDash();
		break;
	default:
		break;
	}
}

void AFlingGameMode::HandleSlamInput()
{
	if (GetPhase() == EFlingPhase::Flying)
	{
		Knight->TrySlam();
	}
}

void AFlingGameMode::HandleSteerInput(float Axis)
{
	Knight->SetSteer(GetPhase() == EFlingPhase::Flying ? Axis : 0.f);
}

void AFlingGameMode::HandleAimInput(float Axis)
{
	if (GetPhase() == EFlingPhase::Aiming)
	{
		Catapult->AddAim(Axis, GetWorld()->GetDeltaSeconds());
	}
}

void AFlingGameMode::OpenShop()
{
	if (GetPhase() != EFlingPhase::Results)
	{
		return;
	}
	// Back at the catapult with the knight in the bowl, seen from the side the upgrade rows leave free.
	Catapult->ResetForAim();
	Catapult->ShowAimArrow(false);
	Knight->AttachToCup(Catapult->GetCup());
	CameraRig->FrameWorkshop(Catapult);
	GetFlingState()->SetPhase(EFlingPhase::Shop);
}

void AFlingGameMode::BeginCharging()
{
	Catapult->StartCharging();
	GetFlingState()->SetPhase(EFlingPhase::Charging);
}

void AFlingGameMode::ReleaseCharge()
{
	const FLaunchRelease Release = Catapult->ReleaseCharge();
	ReleasedMeter = Release.Meter;
	ReleasedSpeedMultiplier = Release.Grade.SpeedMultiplier;
	ReleasedDirection = Release.Direction;

	// The press answers at once (grade popup, small shake); the big payoff waits for the arm.
	AFlingGameState* State = GetFlingState();
	State->SetMeterValue(Release.Meter);
	State->SetLaunchGrade(Release.Grade);
	State->SetPhase(EFlingPhase::Launching);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingLaunchSettings>()->ReleaseFeelPreset, Catapult->GetCup()->GetComponentLocation());
	}
}

void AFlingGameMode::HandleArmReleased()
{
	if (GetPhase() != EFlingPhase::Launching)
	{
		return;
	}
	const UFlingLaunchSettings* LaunchSettings = GetDefault<UFlingLaunchSettings>();
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(this);
	AFlingGameState* State = GetFlingState();

	const float PowerFraction = FMath::Lerp(LaunchSettings->MinPowerFraction, 1.f, ReleasedMeter);
	const float Speed = Progress->GetStat(EFlingStat::LaunchSpeed) * PowerFraction * ReleasedSpeedMultiplier;
	Knight->Launch(ReleasedDirection * Speed, State->GetMaxCharges(), Progress->GetStat(EFlingStat::Bounciness));
	CameraRig->FollowFlight(Knight);

	const FLaunchGrade& Grade = LaunchSettings->EvaluateGrade(ReleasedMeter);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(Grade.FeelPreset, Knight->GetActorLocation());
	}
	State->SetPhase(EFlingPhase::Flying);
}

void AFlingGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (GetPhase())
	{
	case EFlingPhase::Charging:
		GetFlingState()->SetMeterValue(Catapult->GetMeterValue());
		break;
	case EFlingPhase::Flying:
		UpdateFlight(DeltaSeconds);
		break;
	default:
		break;
	}
}

void AFlingGameMode::UpdateFlight(float DeltaSeconds)
{
	AFlingGameState* State = GetFlingState();
	const FVector Position = Knight->GetLanePosition();
	const float DistanceMeters = FMath::Max(Position.X, 0.f) / FlingUnits::CmPerMeter;
	float AlongRoad = 0.f;
	const AFlingRoad* Road = UFlingRoadSubsystem::Get(this)->GetRoute().GetRoad(Position.X, AlongRoad);

	Track->CarryGround(Knight->GetRoadPoint());
	State->SetFlightProgress(DistanceMeters, Position.Z / FlingUnits::CmPerMeter);
	State->EnterZone(GetDefault<UFlingTrackSettings>()->GetZoneIndexAt(Road, AlongRoad));
	CheckJunctions(Position.X);
	CheckBestPassed(DistanceMeters);
	Combo.Tick(DeltaSeconds);
	ShowCombo();

	if (Knight->HasStopped())
	{
		EndRun(ERunEndReason::Stopped);
	}
}

void AFlingGameMode::CheckJunctions(float Distance)
{
	AFlingGameState* State = GetFlingState();
	for (const FFlingRouteJunction& Passed : UFlingRoadSubsystem::Get(this)->GetRoute().GetJunctions())
	{
		if (Distance < Passed.Distance || !Passed.Junction.IsValid())
		{
			continue;
		}
		const FName Id = Passed.Junction->GetJunctionId();
		if (UFlingProgressSubsystem::Get(this)->IsJunctionUnlocked(Id) || State->GetRunStats().FoundJunctions.Contains(Id))
		{
			continue;
		}
		State->ReportJunctionFound(Id);
		if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
		{
			Feel->Play(GetDefault<UFlingRoadSettings>()->JunctionFoundFeelPreset, Knight->GetActorLocation());
		}
	}
}

void AFlingGameMode::CheckBestPassed(float DistanceMeters)
{
	if (BestToPassMeters <= 0.f || DistanceMeters <= BestToPassMeters)
	{
		return;
	}
	BestToPassMeters = 0.f;
	GetFlingState()->ReportBestPassed();
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(GetDefault<UFlingProgressSettings>()->BestPassedFeelPreset, Knight->GetActorLocation());
	}
}

void AFlingGameMode::ShowCombo()
{
	GetFlingState()->SetCombo(Combo.GetCount(), Combo.GetMultiplier(), Combo.GetTimeShare());
}

void AFlingGameMode::AddToCombo(const FVector& Location)
{
	Combo.AddHit();
	ShowCombo();
	const FComboMilestone* Milestone = GetDefault<UFlingComboSettings>()->FindMilestone(Combo.GetCount());
	if (UFlingFeelSubsystem* Feel = Milestone ? UFlingFeelSubsystem::Get(this) : nullptr)
	{
		Feel->Play(Milestone->FeelPreset, Location);
	}
}

void AFlingGameMode::HandleObstacleHit(AFlingObstacle* Obstacle, bool bSmash)
{
	if (GetPhase() != EFlingPhase::Flying || !Obstacle)
	{
		return;
	}
	const FObstacleImpact& Impact = Obstacle->GetDefinition().Impact;
	AFlingGameState* State = GetFlingState();
	const FVector Location = Obstacle->GetActorLocation();
	if (Impact.bBuildsCombo)
	{
		AddToCombo(Location);
	}
	else if (Impact.Coins > 0)
	{
		Combo.AddCoin();
	}
	State->AddRunCoins(Impact.Coins * Combo.GetMultiplier(), Location);
	if (bSmash)
	{
		State->ReportSmash(Location);
	}
	if (Impact.bCountsAsBonk)
	{
		State->AddBonk();
	}
	if (Impact.bEndsRun)
	{
		// The finish line: the run counts as reaching it exactly.
		State->SetFlightProgress(UFlingRoadSubsystem::Get(this)->GetRoute().FindLane(Location).X / FlingUnits::CmPerMeter, 0.f);
		EndRun(Impact.EndReason);
	}
}

void AFlingGameMode::HandleChargesChanged(int32 Charges)
{
	if (GetPhase() == EFlingPhase::Flying)
	{
		GetFlingState()->SetCharges(Charges);
	}
}

void AFlingGameMode::EndRun(ERunEndReason Reason)
{
	if (GetPhase() != EFlingPhase::Flying)
	{
		return;
	}
	AFlingGameState* State = GetFlingState();
	Knight->EndFlight();
	State->SetLastReward(UFlingProgressSubsystem::Get(this)->CompleteRun(State->GetRunStats(), Reason));
	State->SetPhase(EFlingPhase::Landing);

	FTimerDelegate ShowDelegate = FTimerDelegate::CreateUObject(this, &AFlingGameMode::ShowResults, RunSerial);
	GetWorldTimerManager().SetTimer(ResultsTimer, ShowDelegate, GetDefault<UFlingUISettings>()->LandingBeatSeconds, false);
}

void AFlingGameMode::ShowResults(int32 ForRun)
{
	if (ForRun != RunSerial || GetPhase() != EFlingPhase::Landing)
	{
		return;
	}
	GetFlingState()->SetPhase(EFlingPhase::Results);
}

AFlingGameState* AFlingGameMode::GetFlingState() const
{
	return GetGameState<AFlingGameState>();
}

EFlingPhase AFlingGameMode::GetPhase() const
{
	const AFlingGameState* State = GetFlingState();
	return State ? State->GetPhase() : EFlingPhase::None;
}
