// The way the knight will fly this run: the main road, or the main road up to a junction and then the side
// road picked there, and so on. Everything that moves along the road works in lane space through it:
//   X  distance along the route, in cm (0 at the catapult)
//   Y  sideways from the middle of the lane (positive = right)
//   Z  height above the road's surface
// so the same code flies him down a straight, a bend or a slope. Velocities have the same three parts, with
// Z measured against the slope: 0 means flying parallel to the road.
// With no roads in the level it is one endless straight line along +X.
#pragma once

#include "CoreMinimal.h"

class AFlingJunction;
class AFlingRoad;

/** The middle of the road at one distance: where it is and which way it runs. */
struct KNIGHTFLING_API FFlingRoadPoint
{
	/** On the road's surface. */
	FVector Location = FVector::ZeroVector;

	/** Along the road, level (no Z), length 1. */
	FVector Forward = FVector::ForwardVector;

	/** Rise per cm forward (0.1 = climbs 10 cm every metre). */
	float Grade = 0.f;

	FVector GetRight() const { return FVector(-Forward.Y, Forward.X, 0.f); }
	float GetYaw() const { return FMath::RadiansToDegrees(FMath::Atan2(Forward.Y, Forward.X)); }
	float GetPitch() const { return FMath::RadiansToDegrees(FMath::Atan(Grade)); }

	/** Facing along the road and tipped with its slope. */
	FRotator GetRotation() const { return FRotator(GetPitch(), GetYaw(), 0.f); }

	FVector ToWorld(float Side, float Height) const { return Location + GetRight() * Side + FVector(0.f, 0.f, Height); }
	FVector VelocityToWorld(const FVector& Lane) const;
	FVector VelocityToLane(const FVector& World) const;
};

/** A junction the route goes through. */
struct FFlingRouteJunction
{
	TWeakObjectPtr<AFlingJunction> Junction;

	/** Distance along the route, in cm. */
	float Distance = 0.f;
};

class KNIGHTFLING_API FFlingRoute
{
public:
	/** Goes along Road from From to To (cm along that road). */
	void AddPiece(const AFlingRoad& Road, float From, float To);
	void AddJunction(AFlingJunction& Junction, float Distance);

	/** The road at a distance along the route. Runs on straight past both ends. */
	FFlingRoadPoint GetPoint(float Distance) const;

	/** Lane position of Location, looking only near a distance it was at a moment ago. Cheap; for things that move. */
	FVector ToLane(const FVector& Location, float NearDistance) const;

	/** Lane position of Location, searching the whole route. */
	FVector FindLane(const FVector& Location) const;

	FVector ToWorld(const FVector& Lane) const { return GetPoint(Lane.X).ToWorld(Lane.Y, Lane.Z); }

	/** The road at a distance, and how far along that road it is, in cm. Null with no roads in the level. */
	const AFlingRoad* GetRoad(float Distance, float& OutAlongRoad) const;

	/** The road the route ends on: what tells one route's records from another's. */
	const AFlingRoad* GetLastRoad() const;

	/** How sharply the road bends just ahead, in degrees per metre (positive = to the right). */
	float GetBend(float Distance) const;

	const TArray<FFlingRouteJunction>& GetJunctions() const { return Junctions; }
	float GetLength() const { return Length; }

private:
	struct FPiece
	{
		TWeakObjectPtr<const AFlingRoad> Road;
		/** Where the piece starts, along the route and along its road. */
		float Start = 0.f;
		float From = 0.f;
		float Length = 0.f;
	};

	const FPiece* FindPiece(float Distance) const;

	TArray<FPiece> Pieces;
	TArray<FFlingRouteJunction> Junctions;
	float Length = 0.f;
};
