#include "Track/FlingTrack.h"

#include "Art/FlingModelComponent.h"
#include "Art/FlingModelNames.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Settings/FlingTrackSettings.h"
#include "Track/FlingObstacle.h"

namespace
{
	/** Half the thickness of the ground slab, in cm. */
	constexpr float GroundHalfDepth = 100.f;

	/** The word on the best-distance flag: where it sits, from the pole's foot, and its height, in cm. */
	const FVector BestTextOffset(-24.f, 78.f, 470.f);
	constexpr float BestTextSize = 46.f;
}

AFlingTrack::AFlingTrack()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Ground = CreateDefaultSubobject<UBoxComponent>(TEXT("Ground"));
	Ground->SetupAttachment(Root);
	Ground->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Ground->SetCollisionObjectType(ECC_WorldStatic);
	Ground->SetCollisionResponseToAllChannels(ECR_Block);
	Ground->SetGenerateOverlapEvents(false);

	BestMarker = CreateDefaultSubobject<USceneComponent>(TEXT("BestMarker"));
	BestMarker->SetupAttachment(Root);

	BestMarkerModel = CreateDefaultSubobject<UFlingModelComponent>(TEXT("BestMarkerModel"));
	BestMarkerModel->SetupAttachment(BestMarker);

	// Text renders on its +X face; turned to face back down the lane, like the distance signs.
	BestMarkerText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BestMarkerText"));
	BestMarkerText->SetupAttachment(BestMarker);
	BestMarkerText->SetRelativeLocationAndRotation(BestTextOffset, FRotator(0.f, 180.f, 0.f));
	BestMarkerText->SetHorizontalAlignment(EHTA_Center);
	BestMarkerText->SetVerticalAlignment(EVRTA_TextCenter);
	BestMarkerText->SetWorldSize(BestTextSize);
	BestMarkerText->SetTextRenderColor(GetDefault<UFlingTrackSettings>()->SignTextColor.ToFColor(true));
	BestMarkerText->SetText(FText::FromString(TEXT("BEST")));
	BestMarkerText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFlingTrack::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LayGround();
	SetBestMarker(0.f);
}

void AFlingTrack::BeginPlay()
{
	Super::BeginPlay();
	BestMarkerModel->SetModel(FlingModels::BestFlag, EFlingInk::Interactive);
	SetBestMarker(0.f);
	LayGround();
}

void AFlingTrack::LayGround()
{
	const UFlingTrackSettings* Settings = GetDefault<UFlingTrackSettings>();
	const float Start = Settings->GroundStartMeters * FlingUnits::CmPerMeter;
	const float End = Settings->GroundEndMeters * FlingUnits::CmPerMeter;
	Ground->SetBoxExtent(FVector((End - Start) * 0.5f, Settings->GroundHalfWidth, GroundHalfDepth));
	Ground->SetRelativeLocation(FVector((Start + End) * 0.5f, 0.f, -GroundHalfDepth));
}

FLinearColor AFlingTrack::GetSurfaceColor(const FVector& Location) const
{
	return GetDefault<UFlingTrackSettings>()->GetDustColorAt(Location.X / FlingUnits::CmPerMeter);
}

void AFlingTrack::ResetForRun()
{
	for (TActorIterator<AFlingObstacle> It(GetWorld()); It; ++It)
	{
		It->ResetForRun();
	}
}

void AFlingTrack::SetBestMarker(float Meters)
{
	const bool bShow = Meters > 0.f;
	BestMarker->SetVisibility(bShow, true);
	if (bShow)
	{
		BestMarker->SetRelativeLocation(FVector(Meters * FlingUnits::CmPerMeter, GetDefault<UFlingTrackSettings>()->BestFlagY, 0.f));
	}
}
