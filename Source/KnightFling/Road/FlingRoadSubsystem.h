// Knows every road and junction in the level and the route of the current run. The game mode asks it for a
// route built from the player's picks; the knight, camera, ground, signs and sky read that route. In the
// editor's viewport, where there is no run, the nearest road answers instead.
#pragma once

#include "CoreMinimal.h"
#include "Road/FlingRoute.h"
#include "Subsystems/WorldSubsystem.h"

#include "FlingRoadSubsystem.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingRoadSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UFlingRoadSubsystem* Get(const UObject* WorldContext);

	/** Lays the run's route and turns every sign to match. */
	void BuildRoute(const TMap<FName, FName>& Picks);

	/** The route from the catapult that Picks lead along. Picks says which side road to take at a junction, by
	 *  their Ids; a junction without one, or with None, stays on its road. */
	FFlingRoute LayRoute(const TMap<FName, FName>& Picks) const;

	const FFlingRoute& GetRoute() const { return Route; }

	/** Facing along the run's road at Location, tipped with its slope: for effects that point down the lane. */
	FRotator GetFacing(const FVector& Location) const;

	/** Side roads that start at Junction, left to right. */
	TArray<AFlingRoad*> FindSideRoads(const AFlingJunction& Junction) const;

	/** Junctions on Road, nearest its start first. */
	TArray<AFlingJunction*> FindJunctions(const AFlingRoad& Road) const;

	/** Every junction in the level, nearest the catapult first. */
	TArray<AFlingJunction*> FindAllJunctions() const;

	/** The road nearest to Location, picked or not, and how far along it that is, in cm. */
	const AFlingRoad* FindNearestRoad(const FVector& Location, float& OutAlongRoad) const;

	/** How far a knight has flown when he reaches a spot on Road, whatever this run's route is, in cm. */
	float GetDistanceFromCatapult(const AFlingRoad* Road, float AlongRoad) const;

private:
	AFlingRoad* FindMainRoad() const;

	/** The side road picked at a junction, or null to stay on its road. */
	const AFlingRoad* FindPickedRoad(const AFlingJunction& Junction, const TMap<FName, FName>& Picks) const;

	FFlingRoute Route;
};
