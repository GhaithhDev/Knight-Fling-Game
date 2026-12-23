#include "Road/FlingRoad.h"

#include "Art/FlingArtSubsystem.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "Settings/FlingRoadSettings.h"

namespace
{
	/** Steps the engine measures each stretch of curve in. Finer than its default, so speed along a bend stays even. */
	constexpr int32 CurveSteps = 40;
}

AFlingRoad::AFlingRoad()
{
	PrimaryActorTick.bCanEverTick = false;

	Curve = CreateDefaultSubobject<USplineComponent>(TEXT("Curve"));
	SetRootComponent(Curve);
	Curve->ReparamStepsPerSegment = CurveSteps;
	Curve->SetMobility(EComponentMobility::Movable);
	Curve->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFlingRoad::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawRoad();
}

void AFlingRoad::BeginPlay()
{
	Super::BeginPlay();
	DrawRoad();
}

float AFlingRoad::GetLength() const
{
	return Curve->GetSplineLength();
}

FFlingRoadPoint AFlingRoad::GetPoint(float Distance) const
{
	const float OnCurve = FMath::Clamp(Distance, 0.f, GetLength());
	const FVector Direction = Curve->GetDirectionAtDistanceAlongSpline(OnCurve, ESplineCoordinateSpace::World);

	FFlingRoadPoint Point;
	Point.Forward = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Point.Grade = Direction.Z / FMath::Max(Direction.Size2D(), UE_KINDA_SMALL_NUMBER);
	Point.Location = Curve->GetLocationAtDistanceAlongSpline(OnCurve, ESplineCoordinateSpace::World) + Direction * (Distance - OnCurve);
	return Point;
}

float AFlingRoad::FindDistance(const FVector& Location) const
{
	return Curve->GetDistanceAlongSplineAtSplineInputKey(Curve->FindInputKeyClosestToWorldLocation(Location));
}

void AFlingRoad::DrawRoad()
{
	for (USplineMeshComponent* Piece : Pieces)
	{
		if (Piece)
		{
			Piece->DestroyComponent();
		}
	}
	Pieces.Reset();
	if (!bDrawRoad)
	{
		return;
	}
	const UFlingRoadSettings* Settings = GetDefault<UFlingRoadSettings>();
	DrawAlong(Settings->BedModel, Settings->BedModelLength, 0.f);
	DrawAlong(Settings->LeftWallModel, Settings->WallModelLength, LeftWallStartMeters * FlingUnits::CmPerMeter);
	DrawAlong(Settings->RightWallModel, Settings->WallModelLength, RightWallStartMeters * FlingUnits::CmPerMeter);
}

void AFlingRoad::DrawAlong(FName Model, float PieceLength, float From)
{
	UFlingArtSubsystem* Art = GetWorld()->GetSubsystem<UFlingArtSubsystem>();
	UStaticMesh* Mesh = Art ? Art->GetMesh(Model) : nullptr;
	const float Room = GetLength() - From;
	if (!Mesh || Room <= 0.f || PieceLength <= 0.f)
	{
		return;
	}
	// A whole number of copies, each stretched a little so the last one ends exactly where the road does.
	const int32 Count = FMath::Max(FMath::RoundToInt(Room / PieceLength), 1);
	const float Step = Room / Count;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Near = From + Step * Index;
		const float Far = Near + Step;
		USplineMeshComponent* Piece = NewObject<USplineMeshComponent>(this, NAME_None, RF_Transient);
		Piece->SetMobility(EComponentMobility::Movable);
		Piece->SetupAttachment(Curve);
		Piece->SetStaticMesh(Mesh);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCanEverAffectNavigation(false);
		Piece->SetForwardAxis(ESplineMeshAxis::X, false);
		Piece->SetStartAndEnd(
			Curve->GetLocationAtDistanceAlongSpline(Near, ESplineCoordinateSpace::Local),
			Curve->GetDirectionAtDistanceAlongSpline(Near, ESplineCoordinateSpace::Local) * Step,
			Curve->GetLocationAtDistanceAlongSpline(Far, ESplineCoordinateSpace::Local),
			Curve->GetDirectionAtDistanceAlongSpline(Far, ESplineCoordinateSpace::Local) * Step,
			true);
		Piece->RegisterComponent();
		Pieces.Add(Piece);
	}
}
