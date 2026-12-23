// Road tunables: what a side road is drawn with, the boards that close the ways not taken, what changing
// your mind costs and what the treasure at the end of a side road pays. Where the roads run is not here:
// that is the map. Project Settings > Knight Fling > Roads.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingRoadSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Roads"))
class KNIGHTFLING_API UFlingRoadSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	/** Models bent along a side road, and how long each is, in cm: the road bed on its bank, and its two walls. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FName BedModel = TEXT("RoadBed");

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "100"))
	float BedModelLength = 2000.f;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FName LeftWallModel = TEXT("RoadWallLeft");

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FName RightWallModel = TEXT("RoadWallRight");

	UPROPERTY(Config, EditAnywhere, Category = "Look", meta = (ClampMin = "100"))
	float WallModelLength = 1600.f;

	/** Boards close a way where it is this far from the road he flies along, middle to middle, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Barriers")
	float BarrierClearance = 1250.f;

	/** How far past the junction to look for that spot, and in what steps, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Barriers")
	float BarrierMaxDistance = 12000.f;

	UPROPERTY(Config, EditAnywhere, Category = "Barriers", meta = (ClampMin = "10"))
	float BarrierStep = 100.f;

	/** Gold to change a junction to a side road once a way was picked there. The first pick, and going back to
	 *  the junction's own road, are always free, so nobody gets stuck on a dead end. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	int32 SwitchCost = 50;

	/** Gold for the treasure at the end of a side road: the first time, and every time after. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	int32 FirstTreasureCoins = 250;

	UPROPERTY(Config, EditAnywhere, Category = "Economy")
	int32 RepeatTreasureCoins = 40;

	/** Feel presets for reaching a junction for the first time and for picking a road (Project Settings > Feel). */
	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName JunctionFoundFeelPreset = TEXT("JunctionFound");

	UPROPERTY(Config, EditAnywhere, Category = "Feedback")
	FName RoadPickedFeelPreset = TEXT("RoadPicked");
};
