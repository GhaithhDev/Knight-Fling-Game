#include "Track/FlingEnvironment.h"

#include "Art/FlingModelComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "KnightFling.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingTrackSettings.h"
#include "Settings/FlingVisualSettings.h"

namespace
{
	/** Radius of the engine's basic sphere, in cm. */
	constexpr float UnitSphereRadius = 50.f;

	FZoneMood Blend(const FZoneMood& From, const FZoneMood& To, float Alpha)
	{
		FZoneMood Result;
		Result.ZoneTint = FMath::Lerp(From.ZoneTint, To.ZoneTint, Alpha);
		Result.HazeColor = FMath::Lerp(From.HazeColor, To.HazeColor, Alpha);
		Result.SkyTop = FMath::Lerp(From.SkyTop, To.SkyTop, Alpha);
		Result.SkyHorizon = FMath::Lerp(From.SkyHorizon, To.SkyHorizon, Alpha);
		Result.CloudLight = FMath::Lerp(From.CloudLight, To.CloudLight, Alpha);
		Result.CloudShade = FMath::Lerp(From.CloudShade, To.CloudShade, Alpha);
		return Result;
	}

	/** Turns off everything that would bend the palette: what a material paints is what the screen shows. */
	void KeepPaintedColors(FPostProcessSettings& Settings)
	{
		Settings.bOverride_AutoExposureMethod = true;
		Settings.AutoExposureMethod = AEM_Manual;
		Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Settings.AutoExposureApplyPhysicalCameraExposure = false;
		Settings.bOverride_AutoExposureBias = true;
		Settings.AutoExposureBias = 0.f;
		Settings.bOverride_ToneCurveAmount = true;
		Settings.ToneCurveAmount = 0.f;
		Settings.bOverride_BlueCorrection = true;
		Settings.BlueCorrection = 0.f;
		Settings.bOverride_ExpandGamut = true;
		Settings.ExpandGamut = 0.f;
		Settings.bOverride_BloomIntensity = true;
		Settings.BloomIntensity = 0.f;
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = 0.f;
		Settings.bOverride_MotionBlurAmount = true;
		Settings.MotionBlurAmount = 0.f;
		Settings.bOverride_AmbientOcclusionIntensity = true;
		Settings.AmbientOcclusionIntensity = 0.f;
	}
}

AFlingEnvironment::AFlingEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);

	Sky = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sky"));
	Sky->SetupAttachment(Root);
	Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sky->SetCastShadow(false);

	Ink = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Ink"));
	Ink->SetupAttachment(Root);
	Ink->bUnbound = true;
	KeepPaintedColors(Ink->Settings);
}

void AFlingEnvironment::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SetUp();
}

void AFlingEnvironment::BeginPlay()
{
	Super::BeginPlay();
	SetUp();
}

void AFlingEnvironment::SetUp()
{
	SetUpSun();
	SetUpSky();
	SetUpBackdrops();
	SetUpInk();
	ApplyMood(nullptr, 0.f);
}

void AFlingEnvironment::SetUpSun()
{
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	Sun->SetWorldRotation(Settings->SunRotation);
	Sun->SetIntensity(Settings->SunIntensity);
	Sun->SetLightColor(FLinearColor::White);
	Sun->SetDynamicShadowDistanceMovableLight(Settings->ShadowDistance);
}

void AFlingEnvironment::SetUpSky()
{
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	Sky->SetStaticMesh(Settings->SkyMesh.LoadSynchronous());
	Sky->SetMaterial(0, Settings->SkyMaterial.LoadSynchronous());
	Sky->SetRelativeScale3D(FVector(Settings->SkyRadius / UnitSphereRadius));
}

void AFlingEnvironment::SetUpBackdrops()
{
	for (const FTrackZone& Zone : GetDefault<UFlingTrackSettings>()->Zones)
	{
		const FName Model = GetDefault<UFlingVisualSettings>()->GetMood(Zone.Mood).Backdrop;
		if (!Model.IsNone() && !Backdrops.Contains(Model))
		{
			UFlingModelComponent* Backdrop = UFlingModelComponent::Create(*this, *GetRootComponent(), Model, EFlingInk::Scenery);
			Backdrop->SetCastShadow(false);
			Backdrops.Add(Model, Backdrop);
		}
	}
}

void AFlingEnvironment::SetUpInk()
{
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	UMaterialInterface* Base = Settings->InkMaterial.LoadSynchronous();
	if (!Base)
	{
		UE_LOG(LogFling, Warning, TEXT("No ink material. Run SourceArt/unreal/import_art.py."));
		return;
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	Material->SetFlags(RF_Transient);
	// A white surface facing the sun reflects intensity / pi; the shader divides by that to get 0 to 1.
	Material->SetScalarParameterValue(TEXT("KeyBrightness"), Settings->SunIntensity / PI);
	Material->SetScalarParameterValue(TEXT("ToneSoftness"), Settings->ToneSoftness);
	Material->SetScalarParameterValue(TEXT("LightHue"), Settings->LightHue);
	Material->SetScalarParameterValue(TEXT("InkWidth"), Settings->InkWidth);
	Material->SetScalarParameterValue(TEXT("HeroInk"), Settings->HeroInk);
	Material->SetScalarParameterValue(TEXT("CreaseInk"), Settings->CreaseInk);
	Material->SetScalarParameterValue(TEXT("GrainStrength"), Settings->GrainStrength);
	Material->SetVectorParameterValue(TEXT("ToneSteps"), FLinearColor(Settings->ToneSteps.X, Settings->ToneSteps.Y, 0.f));
	Material->SetVectorParameterValue(TEXT("ShadeTone"), Settings->ShadeTone);
	Material->SetVectorParameterValue(TEXT("MiddleTone"), Settings->MiddleTone);
	Material->SetVectorParameterValue(TEXT("Haze"), FLinearColor(Settings->HazeRange.X, Settings->HazeRange.Y, Settings->HazeMax));
	Material->SetVectorParameterValue(TEXT("InkColor"), Settings->InkColor);
	Material->SetVectorParameterValue(TEXT("InkFade"), FLinearColor(Settings->InkFade.X, Settings->InkFade.Y, 0.f));
	Ink->Settings.WeightedBlendables.Array.Reset();
	Ink->Settings.AddBlendable(Material, 1.f);
}

void AFlingEnvironment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FollowView();
}

#if WITH_EDITOR
void AFlingEnvironment::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	if (!EditorFrame.IsValid() && GetWorld()->WorldType == EWorldType::Editor)
	{
		EditorFrame = FWorldDelegates::OnWorldTickStart.AddUObject(this, &AFlingEnvironment::FollowEditorView);
	}
}

void AFlingEnvironment::Destroyed()
{
	FWorldDelegates::OnWorldTickStart.Remove(EditorFrame);
	EditorFrame.Reset();
	Super::Destroyed();
}

void AFlingEnvironment::FollowEditorView(UWorld* World, ELevelTick TickType, float DeltaSeconds)
{
	if (World == GetWorld())
	{
		FollowView();
	}
}
#endif

void AFlingEnvironment::FollowView()
{
	FVector View;
	if (FindView(View))
	{
		SetActorLocation(FVector(View.X, View.Y, 0.f));
		float AlongRoad = 0.f;
		const AFlingRoad* Road = FindRoad(View, AlongRoad);
		ApplyMood(Road, AlongRoad);
	}
}

const AFlingRoad* AFlingEnvironment::FindRoad(const FVector& View, float& OutAlongRoad) const
{
	const UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	if (!GetWorld()->IsGameWorld())
	{
		return Roads->FindNearestRoad(View, OutAlongRoad);
	}
	return Roads->GetRoute().GetRoad(Roads->GetRoute().FindLane(View).X, OutAlongRoad);
}

bool AFlingEnvironment::FindView(FVector& OutLocation) const
{
	const UWorld* World = GetWorld();
	if (!World->IsGameWorld())
	{
		if (World->ViewLocationsRenderedLastFrame.IsEmpty())
		{
			return false;
		}
		OutLocation = World->ViewLocationsRenderedLastFrame[0];
		return true;
	}
	const APlayerController* Player = World->GetFirstPlayerController();
	if (!Player || !Player->PlayerCameraManager)
	{
		return false;
	}
	OutLocation = Player->PlayerCameraManager->GetCameraLocation();
	return true;
}

AFlingEnvironment::FMix AFlingEnvironment::MixMoods(const AFlingRoad* Road, float AlongRoad) const
{
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	const bool bSideRoad = Road && Road->GetStart();
	const FName RoadId = bSideRoad ? Road->GetRoadId() : NAME_None;

	FMix Mix;
	bool bStarted = false;
	if (bSideRoad)
	{
		Mix = MixMoods(Road->GetStart()->GetRoad(), Road->GetStart()->GetDistance());
		bStarted = true;
	}
	// Walk the road's zones in order, blending each in around its start line.
	for (const FTrackZone& Zone : GetDefault<UFlingTrackSettings>()->Zones)
	{
		if (Zone.Road != RoadId)
		{
			continue;
		}
		const FZoneMood& Next = Settings->GetMood(Zone.Mood);
		const float Half = Settings->MoodBlendMeters * 0.5f;
		const float Alpha = bStarted ? FMath::SmoothStep(Zone.StartMeters - Half, Zone.StartMeters + Half, AlongRoad / FlingUnits::CmPerMeter) : 1.f;
		Mix.Mood = Blend(Mix.Mood, Next, Alpha);
		for (TPair<FName, float>& Backdrop : Mix.Backdrops)
		{
			Backdrop.Value *= 1.f - Alpha;
		}
		Mix.Backdrops.FindOrAdd(Next.Backdrop) += Alpha;
		bStarted = true;
	}
	return Mix;
}

void AFlingEnvironment::ApplyMood(const AFlingRoad* Road, float AlongRoad)
{
	const FMix Mix = MixMoods(Road, AlongRoad);
	if (Mix.Backdrops.IsEmpty())
	{
		return;
	}
	WriteColors(Mix.Mood);
	for (const TPair<FName, TObjectPtr<UFlingModelComponent>>& Pair : Backdrops)
	{
		const float Weight = Mix.Backdrops.FindRef(Pair.Key);
		Pair.Value->SetVisibility(Weight > 0.f);
		Pair.Value->SetRelativeLocation(FVector(0.f, 0.f, -(1.f - Weight) * GetDefault<UFlingVisualSettings>()->BackdropSink));
	}
}

void AFlingEnvironment::WriteColors(const FZoneMood& Mood)
{
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	UMaterialParameterCollection* Collection = Settings->ArtCollection.LoadSynchronous();
	UMaterialParameterCollectionInstance* Colors = Collection ? GetWorld()->GetParameterCollectionInstance(Collection) : nullptr;
	if (!Colors)
	{
		return;
	}
	Colors->SetVectorParameterValue(TEXT("ToKeyWS"), FLinearColor(-Settings->SunRotation.Vector()));
	Colors->SetVectorParameterValue(TEXT("ZoneTint"), Mood.ZoneTint);
	Colors->SetVectorParameterValue(TEXT("HazeColor"), Mood.HazeColor);
	Colors->SetVectorParameterValue(TEXT("SkyTop"), Mood.SkyTop);
	Colors->SetVectorParameterValue(TEXT("SkyHorizon"), Mood.SkyHorizon);
	Colors->SetVectorParameterValue(TEXT("CloudLight"), Mood.CloudLight);
	Colors->SetVectorParameterValue(TEXT("CloudShade"), Mood.CloudShade);
}
