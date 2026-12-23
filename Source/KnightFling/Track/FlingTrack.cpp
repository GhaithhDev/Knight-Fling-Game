#include "Track/FlingTrack.h"

#include "Art/FlingModelComponent.h"
#include "Art/FlingModelNames.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Road/FlingRoadSubsystem.h"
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
	const float HalfSize = GetDefault<UFlingTrackSettings>()->GroundHalfSize;
	Ground->InitBoxExtent(FVector(HalfSize, HalfSize, GroundHalfDepth));
	Ground->SetRelativeLocation(FVector(0.f, 0.f, -GroundHalfDepth));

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
	SetBestMarker(0.f);
}

void AFlingTrack::BeginPlay()
{
	Super::BeginPlay();
	BestMarkerModel->SetModel(FlingModels::BestFlag, EFlingInk::Interactive);
	SetBestMarker(0.f);
}

void AFlingTrack::CarryGround(const FFlingRoadPoint& Point)
{
	const FRotator Rotation = Point.GetRotation();
	const FVector Center = Point.Location - FRotationMatrix(Rotation).GetUnitAxis(EAxis::Z) * GroundHalfDepth;
	// Teleported, so the slab never pushes the knight along.
	Ground->SetWorldLocationAndRotation(Center, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
}

FLinearColor AFlingTrack::GetSurfaceColor(const FVector& Location) const
{
	const FFlingRoute& Route = UFlingRoadSubsystem::Get(this)->GetRoute();
	float AlongRoad = 0.f;
	const AFlingRoad* Road = Route.GetRoad(Route.FindLane(Location).X, AlongRoad);
	return GetDefault<UFlingTrackSettings>()->GetDustColorAt(Road, AlongRoad);
}

void AFlingTrack::ResetForRun()
{
	for (TActorIterator<AFlingObstacle> It(GetWorld()); It; ++It)
	{
		It->ResetForRun();
	}
	CarryGround(UFlingRoadSubsystem::Get(this)->GetRoute().GetPoint(0.f));
}

void AFlingTrack::SetBestMarker(float Meters)
{
	const bool bShow = Meters > 0.f;
	BestMarker->SetVisibility(bShow, true);
	if (bShow)
	{
		const FFlingRoadPoint Point = UFlingRoadSubsystem::Get(this)->GetRoute().GetPoint(Meters * FlingUnits::CmPerMeter);
		BestMarker->SetWorldLocationAndRotation(Point.ToWorld(GetDefault<UFlingTrackSettings>()->BestFlagY, 0.f), FRotator(0.f, Point.GetYaw(), 0.f));
	}
}
