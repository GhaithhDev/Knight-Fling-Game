// What stands where on the parchment, worked out once each time the map opens: every road's line, the
// pictures beside them, name plates, and the clouds over what nobody has reached. The main road follows the
// winding line in the settings; side roads leave it to the same side and as far as they do in the level.
// Reads Project Settings > Knight Fling > Map. All positions are in the parchment picture's own pixels.
#pragma once

#include "CoreMinimal.h"
#include "Road/FlingChart.h"

struct FFlingSheetPicture
{
	FName Picture;
	/** Its bottom middle. */
	FVector2f Foot = FVector2f::ZeroVector;
	float Height = 0.f;
};

struct FFlingSheetLabel
{
	FText Text;
	FVector2f Center = FVector2f::ZeroVector;
};

struct FFlingSheetRoad
{
	TArray<FVector2f> Line;
	bool bMain = false;
};

class FFlingMapSheet
{
public:
	FFlingMapSheet() = default;
	explicit FFlingMapSheet(const FFlingChart& Chart);

	/** Where a spot in the level, in world metres, is on the parchment. */
	FVector2f ToSheet(const FVector2f& WorldMeters) const;

	/** Roads that were found, side roads first so the main road lies on top. */
	TArray<FFlingSheetRoad> Roads;

	/** The way he takes now. */
	TArray<FVector2f> Way;

	/** Landmarks, chests, trees and rocks, furthest up the parchment first. */
	TArray<FFlingSheetPicture> Pictures;
	TArray<FFlingSheetPicture> Flags;
	TArray<FFlingSheetLabel> Labels;
	TArray<FFlingSheetPicture> Clouds;

private:
	void BendMainRoad();
	void AddRoad(const FFlingChartRoad& Road);
	void AddLandmarks(const FFlingChart& Chart);
	void AddClouds(const FFlingChartRoad& Road, FRandomStream& Random);
	void AddScatter(FRandomStream& Random);
	bool IsClear(const FVector2f& Spot, float Gap) const;

	/** The spot a share (0 to 1, and on past both ends) of the way along the main road's line, and which way it runs. */
	FVector2f GetMainPoint(float Share, FVector2f& OutAlong) const;

	/** The main road's own middle line in the level, kept so ToSheet works after the chart is gone. */
	TArray<FVector2f> MainWorld;
	float MainMeters = 1.f;
	TArray<FVector2f> MainLine;
	float MainLineLength = 1.f;
	TArray<FVector2f> RoadSpots;
	/** The parts of the roads somebody has reached; no cloud lies on them. */
	TArray<FVector2f> KnownSpots;
};
