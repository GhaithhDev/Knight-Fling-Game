// The roads as a map needs them: flat lines in metres, how far along each the player has got, and where each
// one ends. Surveyed from the road, junction and obstacle actors in the level, the progress save and the
// current run, so a road added to the level is on every map without being listed anywhere.
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"

class AFlingRoad;

struct KNIGHTFLING_API FFlingChartRoad
{
	/** None = the main road, as in saves and settings. */
	FName Id;
	FText Name;
	TWeakObjectPtr<const AFlingRoad> Road;

	/** The middle of the road seen from above, in world metres (X forward from the catapult, Y right), evenly spaced. */
	TArray<FVector2f> Points;

	/** From its start to where a run on it ends, in metres, and what stands there. */
	float LengthMeters = 0.f;
	ERunEndReason EndReason = ERunEndReason::Stopped;

	/** The junction it starts at was reached. Always true for the main road. */
	bool bFound = false;

	/** How far along it anyone has been, and the best run that ended on it (0 = none), in metres. */
	float KnownMeters = 0.f;
	float BestMeters = 0.f;

	/** The spot a distance along it, in metres. Stops at both ends. */
	FVector2f GetPoint(float Meters) const;
};

struct KNIGHTFLING_API FFlingChart
{
	/** Gap between two points of a line, in metres. */
	static constexpr float PointGap = 4.f;

	/** The main road first. */
	TArray<FFlingChartRoad> Roads;

	/** The way the picks made so far lead, from the catapult to its end. */
	TArray<FVector2f> Way;

	static FFlingChart Survey(const UWorld& World);

	/** None = the main road. Null when the level has no such road. */
	const FFlingChartRoad* FindRoad(FName Id) const;

private:
	void AddRoad(const AFlingRoad& Road, const UWorld& World);
	void MarkEnds(const UWorld& World);
	void MarkKnown(const UWorld& World);
	void LayWay(const UWorld& World);
	FFlingChartRoad* FindRoad(const AFlingRoad* Road);
};
