#include "Track/FlingObstacle.h"

#include "Art/FlingModelComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Feel/FlingDebris.h"
#include "Feel/FlingEasing.h"
#include "Feel/FlingFeelSubsystem.h"
#include "Knight/FlingKnight.h"
#include "KnightFling.h"

AFlingObstacle::AFlingObstacle()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Trigger = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionObjectType(ECC_WorldDynamic);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);

	Model = CreateDefaultSubobject<UFlingModelComponent>(TEXT("Model"));
	Model->SetupAttachment(Root);
}

void AFlingObstacle::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyDefinition();
}

void AFlingObstacle::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Before anyone's BeginPlay: the game mode may reset the track before this obstacle has begun.
	PlacedTransform = GetActorTransform();
}

void AFlingObstacle::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AFlingObstacle::HandleTriggerOverlap);
	ResetForRun();
}

void AFlingObstacle::ApplyDefinition()
{
	const FObstacleDefinition* Row = GetDefault<UFlingObstacleSettings>()->FindObstacle(ObstacleId);
	if (!Row)
	{
		UE_LOG(LogFling, Warning, TEXT("%s: no obstacle called '%s' in Project Settings > Knight Fling > Obstacles."), *GetName(), *ObstacleId.ToString());
	}
	Definition = Row ? *Row : FObstacleDefinition();
	if (Definition.Model.IsNone())
	{
		Model->SetStaticMesh(nullptr);
	}
	else
	{
		Model->SetModel(Definition.Model, EFlingInk::Interactive);
	}
	Trigger->SetCapsuleSize(Definition.TriggerRadius, FMath::Max(Definition.TriggerRadius, Definition.TriggerHalfWidth));
	Trigger->SetRelativeLocation(Definition.TriggerOffset);
}

void AFlingObstacle::ResetForRun()
{
	State = EState::Waiting;
	LastHitTime = -1.f;
	StateAge = 0.f;
	SquashSpring.Reset();

	SetActorTransform(PlacedTransform, false, nullptr, ETeleportType::ResetPhysics);
	Model->SetRelativeTransform(FTransform::Identity);
	ApplyDefinition();
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
}

void AFlingObstacle::Vanish()
{
	State = EState::Done;
	Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
}

void AFlingObstacle::HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AFlingKnight* Knight = Cast<AFlingKnight>(OtherActor);
	if (!Knight || !Knight->IsFlying() || !CanBeHit())
	{
		return;
	}
	LastHitTime = GetWorld()->GetTimeSeconds();

	Knight->ReceiveObstacleHit(*this);
	PlayHitFeedback();
	React(*Knight);
}

bool AFlingObstacle::CanBeHit() const
{
	if (State != EState::Waiting)
	{
		return false;
	}
	if (LastHitTime < 0.f)
	{
		return true;
	}
	return Definition.RetriggerSeconds > 0.f && GetWorld()->GetTimeSeconds() - LastHitTime >= Definition.RetriggerSeconds;
}

void AFlingObstacle::PlayHitFeedback()
{
	const FVector HitPoint = Definition.BurstOffset.IsZero() ? Trigger->GetComponentLocation() : GetActorTransform().TransformPosition(Definition.BurstOffset);
	AFlingDebris::SpawnBurst(GetWorld(), Definition.BurstStyle, HitPoint, Definition.BurstColor);
	if (UFlingFeelSubsystem* Feel = UFlingFeelSubsystem::Get(this))
	{
		Feel->Play(Definition.FeelPreset, HitPoint);
	}
}

void AFlingObstacle::React(const AFlingKnight& Knight)
{
	const UFlingObstacleSettings* Settings = GetDefault<UFlingObstacleSettings>();
	switch (Definition.Reaction)
	{
	case EObstacleReaction::KnockAway:
		StartKnockAway(Knight);
		break;
	case EObstacleReaction::Shatter:
		Vanish();
		break;
	case EObstacleReaction::Collect:
		State = EState::Collecting;
		StateAge = 0.f;
		Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EObstacleReaction::Squash:
		SquashSpring.Set(1.f - Settings->SquashAmount);
		break;
	default:
		break;
	}
}

void AFlingObstacle::StartKnockAway(const AFlingKnight& Knight)
{
	const UFlingObstacleSettings* Settings = GetDefault<UFlingObstacleSettings>();
	State = EState::KnockedAway;
	StateAge = 0.f;
	Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (!Definition.HitModel.IsNone())
	{
		Model->SetModel(Definition.HitModel, EFlingInk::Interactive);
	}
	// Off to one side, so he clears the lane instead of filling the camera's view.
	const float Side = FMath::RandBool() ? 1.f : -1.f;
	KnockVelocity = Knight.GetRoadPoint().VelocityToWorld(FVector(
		FMath::Max(Knight.GetLaneVelocity().X, 0.f) * Settings->KnockAwayForwardScale,
		Side * Settings->KnockAwaySideSpeed,
		Settings->KnockAwayUpSpeed));
}

void AFlingObstacle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (State)
	{
	case EState::KnockedAway:
		TickKnockAway(DeltaSeconds);
		break;
	case EState::Collecting:
		TickCollect(DeltaSeconds);
		break;
	case EState::Waiting:
		TickWaiting(DeltaSeconds);
		break;
	default:
		break;
	}
}

void AFlingObstacle::TickWaiting(float DeltaSeconds)
{
	if (Definition.IdleSpinDegreesPerSecond != 0.f)
	{
		Model->AddRelativeRotation(FRotator(0.f, Definition.IdleSpinDegreesPerSecond * DeltaSeconds, 0.f));
	}
	if (Definition.IdleHopCm > 0.f)
	{
		// Offset by where it stands, so neighbours don't hop in step.
		const float Phase = GetWorld()->GetTimeSeconds() * Definition.IdleHopHz * PI + GetActorLocation().X;
		Model->SetRelativeLocation(FVector(0.f, 0.f, FMath::Abs(FMath::Sin(Phase)) * Definition.IdleHopCm));
	}
	if (Definition.Reaction == EObstacleReaction::Squash)
	{
		TickSquash(DeltaSeconds);
	}
}

void AFlingObstacle::TickKnockAway(float DeltaSeconds)
{
	const UFlingObstacleSettings* Settings = GetDefault<UFlingObstacleSettings>();
	StateAge += DeltaSeconds;
	if (StateAge >= Settings->KnockAwayLifetime)
	{
		Vanish();
		return;
	}
	KnockVelocity.Z -= Settings->KnockAwayGravity * DeltaSeconds;
	AddActorWorldOffset(KnockVelocity * DeltaSeconds);
	Model->AddRelativeRotation(FRotator(-Settings->KnockAwaySpinDegrees * DeltaSeconds, 0.f, 0.f));
}

void AFlingObstacle::TickCollect(float DeltaSeconds)
{
	const UFlingObstacleSettings* Settings = GetDefault<UFlingObstacleSettings>();
	StateAge += DeltaSeconds;

	const float PopEnd = Settings->CollectPopSeconds;
	const float ShrinkEnd = PopEnd + Settings->CollectShrinkSeconds;
	if (StateAge >= ShrinkEnd)
	{
		Vanish();
		return;
	}

	float Scale;
	if (StateAge < PopEnd)
	{
		Scale = FMath::Lerp(1.f, Settings->CollectPopScale, FlingEasing::Evaluate(EFlingEase::QuadOut, StateAge / PopEnd));
	}
	else
	{
		Scale = FMath::Lerp(Settings->CollectPopScale, 0.f, FlingEasing::Evaluate(EFlingEase::BackIn, (StateAge - PopEnd) / Settings->CollectShrinkSeconds));
	}
	Model->SetRelativeScale3D(FVector(FMath::Max(Scale, 0.01f)));
}

void AFlingObstacle::TickSquash(float DeltaSeconds)
{
	const UFlingObstacleSettings* Settings = GetDefault<UFlingObstacleSettings>();
	SquashSpring.Tick(DeltaSeconds, Settings->SquashSpringHz, Settings->SquashSpringDamping);
	Model->SetRelativeScale3D(SquashSpring.ToSquashScale());
}
