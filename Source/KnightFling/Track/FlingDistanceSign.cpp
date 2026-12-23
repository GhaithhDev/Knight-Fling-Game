#include "Track/FlingDistanceSign.h"

#include "Art/FlingModelComponent.h"
#include "Art/FlingModelNames.h"
#include "Components/TextRenderComponent.h"
#include "Core/FlingUnits.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingTrackSettings.h"

namespace
{
	/** Where the text sits on the DistanceSign model's board, from the sign's origin, in cm. */
	const FVector TextOffset(-21.f, 2.f, 184.f);
}

AFlingDistanceSign::AFlingDistanceSign()
{
	PrimaryActorTick.bCanEverTick = false;

	Model = CreateDefaultSubobject<UFlingModelComponent>(TEXT("Model"));
	SetRootComponent(Model);

	// Text renders on its +X face; turned to face back down the lane, toward the camera.
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(Model);
	Text->SetRelativeLocationAndRotation(TextOffset, FRotator(0.f, 180.f, 0.f));
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFlingDistanceSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowDistance();
}

void AFlingDistanceSign::BeginPlay()
{
	Super::BeginPlay();
	ShowDistance();
}

void AFlingDistanceSign::ShowDistance()
{
	const UFlingTrackSettings* Settings = GetDefault<UFlingTrackSettings>();
	float AlongRoad = GetActorLocation().X;
	const UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	const AFlingRoad* Road = Roads ? Roads->FindNearestRoad(GetActorLocation(), AlongRoad) : nullptr;
	const float Distance = Roads ? Roads->GetDistanceFromCatapult(Road, AlongRoad) : AlongRoad;
	const int32 Meters = FMath::RoundToInt(Distance / FlingUnits::CmPerMeter);
	Model->SetModel(FlingModels::DistanceSign, EFlingInk::Interactive);
	Text->SetWorldSize(Settings->SignTextSize);
	Text->SetTextRenderColor(Settings->SignTextColor.ToFColor(true));
	Text->SetText(FText::FromString(FString::Printf(TEXT("%d m"), Meters)));
}
