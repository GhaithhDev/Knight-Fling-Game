#include "Road/FlingRoute.h"

#include "Core/FlingUnits.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"

namespace
{
	/** Steps taken to home in on a point's distance along the road; each one shrinks the error many times over. */
	constexpr int32 HomingSteps = 4;

	/** Stretch of road ahead a bend is measured over, in cm. */
	constexpr float BendSpan = 600.f;
}

FVector FFlingRoadPoint::VelocityToWorld(const FVector& Lane) const
{
	return Forward * Lane.X + GetRight() * Lane.Y + FVector(0.f, 0.f, Lane.Z + Lane.X * Grade);
}

FVector FFlingRoadPoint::VelocityToLane(const FVector& World) const
{
	const float Along = FVector::DotProduct(World, Forward);
	return FVector(Along, FVector::DotProduct(World, GetRight()), World.Z - Along * Grade);
}

void FFlingRoute::AddPiece(const AFlingRoad& Road, float From, float To)
{
	FPiece& Piece = Pieces.AddDefaulted_GetRef();
	Piece.Road = &Road;
	Piece.Start = Length;
	Piece.From = From;
	Piece.Length = FMath::Max(To - From, 0.f);
	Length += Piece.Length;
}

void FFlingRoute::AddJunction(AFlingJunction& Junction, float Distance)
{
	Junctions.Add({ &Junction, Distance });
}

const FFlingRoute::FPiece* FFlingRoute::FindPiece(float Distance) const
{
	const FPiece* Found = nullptr;
	for (const FPiece& Piece : Pieces)
	{
		if (!Found || Piece.Start <= Distance)
		{
			Found = &Piece;
		}
	}
	return Found && Found->Road.IsValid() ? Found : nullptr;
}

FFlingRoadPoint FFlingRoute::GetPoint(float Distance) const
{
	const FPiece* Piece = FindPiece(Distance);
	if (!Piece)
	{
		FFlingRoadPoint Straight;
		Straight.Location.X = Distance;
		return Straight;
	}
	return Piece->Road->GetPoint(Distance - Piece->Start + Piece->From);
}

FVector FFlingRoute::ToLane(const FVector& Location, float NearDistance) const
{
	float Distance = NearDistance;
	FFlingRoadPoint Point = GetPoint(Distance);
	for (int32 Step = 0; Step < HomingSteps; ++Step)
	{
		Distance += FVector::DotProduct(Location - Point.Location, Point.Forward);
		Point = GetPoint(Distance);
	}
	const FVector Offset = Location - Point.Location;
	return FVector(Distance, FVector::DotProduct(Offset, Point.GetRight()), Offset.Z);
}

FVector FFlingRoute::FindLane(const FVector& Location) const
{
	float Nearest = Location.X;
	double NearestGap = TNumericLimits<double>::Max();
	for (const FPiece& Piece : Pieces)
	{
		if (!Piece.Road.IsValid())
		{
			continue;
		}
		const float Along = FMath::Clamp(Piece.Road->FindDistance(Location), Piece.From, Piece.From + Piece.Length);
		const double Gap = FVector::DistSquared2D(Location, Piece.Road->GetPoint(Along).Location);
		if (Gap < NearestGap)
		{
			NearestGap = Gap;
			Nearest = Piece.Start + Along - Piece.From;
		}
	}
	return ToLane(Location, Nearest);
}

const AFlingRoad* FFlingRoute::GetRoad(float Distance, float& OutAlongRoad) const
{
	const FPiece* Piece = FindPiece(Distance);
	OutAlongRoad = Piece ? Distance - Piece->Start + Piece->From : Distance;
	return Piece ? Piece->Road.Get() : nullptr;
}

float FFlingRoute::GetBend(float Distance) const
{
	const float Turn = FMath::FindDeltaAngleDegrees(GetPoint(Distance).GetYaw(), GetPoint(Distance + BendSpan).GetYaw());
	return Turn / (BendSpan / FlingUnits::CmPerMeter);
}

const AFlingRoad* FFlingRoute::GetLastRoad() const
{
	return Pieces.IsEmpty() ? nullptr : Pieces.Last().Road.Get();
}
