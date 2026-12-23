#include "Feel/FlingPulse.h"

#include "Art/FlingModelComponent.h"
#include "Engine/World.h"
#include "Feel/FlingEasing.h"
#include "KnightFling.h"
#include "Road/FlingRoadSubsystem.h"

AFlingPulse::AFlingPulse()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Model = CreateDefaultSubobject<UFlingModelComponent>(TEXT("Model"));
	Model->SetupAttachment(Root);
	Model->SetCastShadow(false);
}

void AFlingPulse::Spawn(UWorld* World, FName StyleName, const FVector& Location, AActor* Follow)
{
	if (!World || StyleName.IsNone())
	{
		return;
	}
	const FPulseStyle* Style = GetDefault<UFlingFeelSettings>()->Pulses.Find(StyleName);
	if (!Style)
	{
		UE_LOG(LogFling, Warning, TEXT("Pulse '%s' is not in the feel settings."), *StyleName.ToString());
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFlingPulse* Pulse = World->SpawnActor<AFlingPulse>(AFlingPulse::StaticClass(), Location, UFlingRoadSubsystem::Get(World)->GetFacing(Location), Params);
	if (!Pulse)
	{
		return;
	}
	if (Follow)
	{
		Pulse->AttachToActor(Follow, FAttachmentTransformRules::KeepWorldTransform);
	}
	Pulse->Style = *Style;
	Pulse->Model->SetModel(Style->Model, EFlingInk::None);
	Pulse->Model->SetRelativeLocationAndRotation(Style->Offset, Style->Rotation);
	Pulse->Model->SetRelativeScale3D(Style->StartScale);
}

void AFlingPulse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Age >= Style.Seconds)
	{
		Destroy();
		return;
	}
	const float Alpha = FlingEasing::Evaluate(EFlingEase::QuadOut, Age / Style.Seconds);
	Model->SetRelativeScale3D(FMath::Lerp(Style.StartScale, Style.EndScale, Alpha));
}
