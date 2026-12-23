#include "Feel/FlingDebris.h"

#include "Art/FlingArtSubsystem.h"
#include "Art/FlingModelComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingFeelSettings.h"

int32 AFlingDebris::LiveCount = 0;

namespace
{
	/** Share of a piece's life spent shrinking away at the end. */
	constexpr float ShrinkShare = 0.3f;

	/** Radius of a full-size piece's solid ball, in cm: thin enough to lie close to the ground. */
	constexpr float BodyRadius = 18.f;
}

AFlingDebris::AFlingDebris()
{
	PrimaryActorTick.bCanEverTick = true;

	Body = CreateDefaultSubobject<USphereComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->InitSphereRadius(BodyRadius);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Body->SetCollisionObjectType(ECC_WorldDynamic);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCanEverAffectNavigation(false);

	Model = CreateDefaultSubobject<UFlingModelComponent>(TEXT("Model"));
	Model->SetupAttachment(Body);
	Model->SetCastShadow(false);
}

void AFlingDebris::SpawnBurst(UWorld* World, FName StyleName, const FVector& Location, const FLinearColor& Tint, float Scale, const FVector& Direction)
{
	if (!World || StyleName.IsNone())
	{
		return;
	}
	const UFlingFeelSettings* Settings = GetDefault<UFlingFeelSettings>();
	const FBurstStyle* Style = Settings->Bursts.Find(StyleName);
	if (!Style)
	{
		return;
	}

	const int32 Wanted = FMath::Max(1, FMath::RoundToInt(Style->Count * Scale));
	const int32 Count = FMath::Min(Wanted, Settings->MaxDebrisPieces - LiveCount);
	UMaterialInterface* Tinted = Tint.Equals(FLinearColor::White) ? nullptr : World->GetSubsystem<UFlingArtSubsystem>()->GetTintedMaterial(Tint);
	const FVector Bias = Direction.GetSafeNormal() * Style->UpBias;

	// Pieces favour the sides of the road, clear of the camera's view down the middle.
	const FVector Across = FRotationMatrix(UFlingRoadSubsystem::Get(World)->GetFacing(Location)).GetUnitAxis(EAxis::Y);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		AFlingDebris* Piece = World->SpawnActor<AFlingDebris>(AFlingDebris::StaticClass(), Location, FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), 0.f), Params);
		if (!Piece)
		{
			continue;
		}
		const float Size = Style->Size * (1.f + FMath::FRandRange(-Style->SizeJitter, Style->SizeJitter));
		const float Speed = Style->Speed * FMath::Sqrt(Scale) * (1.f + FMath::FRandRange(-Style->SpeedJitter, Style->SpeedJitter));
		FVector Heading = FMath::VRand() + Bias;
		Heading += Across * FMath::Sign(FVector::DotProduct(Heading, Across)) * Style->SideBias;
		Heading.Normalize();

		Piece->Model->SetModel(Style->Model, EFlingInk::Scenery);
		if (Tinted)
		{
			Piece->Model->SetMaterial(0, Tinted);
		}
		Piece->BaseScale = FVector(Size / 100.f);
		Piece->SetActorScale3D(Piece->BaseScale);
		Piece->Launch(Heading * Speed, Style->Lifetime);
	}
}

void AFlingDebris::BeginPlay()
{
	Super::BeginPlay();
	++LiveCount;
}

void AFlingDebris::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	--LiveCount;
	Super::EndPlay(EndPlayReason);
}

void AFlingDebris::Launch(const FVector& Velocity, float InLifetime)
{
	Lifetime = FMath::Max(InLifetime, 0.05f);
	Body->SetSimulatePhysics(true);
	Body->SetPhysicsLinearVelocity(Velocity);
	Body->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 720.f);
}

void AFlingDebris::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	const float ShrinkStart = Lifetime * (1.f - ShrinkShare);
	if (Age > ShrinkStart)
	{
		const float Alpha = (Age - ShrinkStart) / (Lifetime - ShrinkStart);
		SetActorScale3D(BaseScale * FMath::Max(0.01f, 1.f - Alpha));
	}
}
