// Map tunables: how the roads are laid on the parchment, the landmarks and trees painted along them, the
// clouds over what nobody has reached, and the round minimap. The roads themselves are not here: every map is
// drawn from the road actors in the level. Positions on the parchment are in pixels of its 1920 x 1080 picture.
// Project Settings > Knight Fling > Map.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingMapSettings.generated.h"

/** A place on the parchment: a picture beside the road, its name, or both. */
USTRUCT(BlueprintType)
struct FMapLandmark
{
	GENERATED_BODY()

	/** UI_<Name> in /Game/Art/Pictures. None = only the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	FName Picture;

	/** The road it stands at, by its Road Id (None = the main road), and how far along it, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	FName Road;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	float Meters = 0.f;

	/** From that spot on the road to the picture's foot, and the picture's height, in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	FVector2D Offset = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	float Height = 120.f;

	/** The name on its paper plate. Empty = no plate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	FText Label;

	/** From the spot on the road to the middle of the plate, in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	FVector2D LabelOffset = FVector2D::ZeroVector;

	/** Sticks out of the clouds before anyone has got there: the goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landmark")
	bool bAlwaysShown = false;
};

/** Trees or rocks strewn over a part of the parchment, clear of the roads. */
USTRUCT(BlueprintType)
struct FMapScatter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FName Picture;

	/** The two corners of the part they stand in, in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FVector2D From = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FVector2D To = FVector2D::ZeroVector;

	/** Most that are placed; spots too close to a road or another picture are left out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	int32 Count = 10;

	/** Height in pixels; each one is up to a quarter bigger or smaller. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	float Height = 60.f;
};

/** Scenery in the level that shows on the minimap. */
USTRUCT(BlueprintType)
struct FMinimapScenery
{
	GENERATED_BODY()

	/** The model, without SM_. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenery")
	FName Model;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenery")
	FName Picture;

	/** Height on the minimap, in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scenery")
	float Height = 26.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Map"))
class KNIGHTFLING_API UFlingMapSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingMapSettings();

	/** The parchment and its size in pixels, which all positions on it are in. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	FName PaperPicture = TEXT("MapPaper");

	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	FVector2D PaperSize = FVector2D(1920.0, 1080.0);

	/** The main road's winding line, from the catapult to its end. Side roads leave it as they do in the level. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	TArray<FVector2D> MainRoadLine;

	/** Width of the main road and of side roads, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float MainRoadWidth = 40.f;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float SideRoadWidth = 24.f;

	/** How far side roads swing away from the main road, compared with the level (1 = the same). */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float SideStretch = 1.25f;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment", meta = (TitleProperty = "Picture"))
	TArray<FMapLandmark> Landmarks;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment", meta = (TitleProperty = "Picture"))
	TArray<FMapScatter> Scatter;

	/** Gap kept between scattered pictures and the middle of any road, landmark or each other, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float ScatterClearance = 58.f;

	/** Size of the text on the name plates, in points. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	int32 LabelFontSize = 24;

	/** Height of the treasure chest, the best-distance flag and the knight's helmet, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float ChestHeight = 74.f;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float FlagHeight = 88.f;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float HelmetHeight = 78.f;

	/** The helmet bobs this far, in pixels, once every so many seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float HelmetBob = 7.f;

	UPROPERTY(Config, EditAnywhere, Category = "Parchment")
	float HelmetBobSeconds = 1.2f;

	/** Height of one cloud and the gap between two along a road, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Clouds")
	float CloudHeight = 150.f;

	UPROPERTY(Config, EditAnywhere, Category = "Clouds", meta = (ClampMin = "20"))
	float CloudGap = 88.f;

	/** Clouds stand up to this far to either side of the road, in pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Clouds")
	float CloudSpread = 95.f;

	/** How much road past the furthest run stays clear of them, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Clouds")
	float CloudMarginMeters = 40.f;

	/** They drift this far, in pixels, once every so many seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Clouds")
	float CloudDrift = 9.f;

	UPROPERTY(Config, EditAnywhere, Category = "Clouds")
	float CloudDriftSeconds = 7.f;

	/** The main road, side roads, and the dashes along the way he takes now. Other dashes are paper-coloured. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor MainRoadColor;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor SideRoadColor;

	/** How much of the level fits between the middle and the rim of the minimap, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Minimap", meta = (ClampMin = "10"))
	float MinimapReachMeters = 62.f;

	/** Its size across, in pixels at 1080p. */
	UPROPERTY(Config, EditAnywhere, Category = "Minimap")
	float MinimapSize = 270.f;

	/** The knight stands this far below its middle (0 = the middle, 1 = the rim), so more of the road ahead shows. */
	UPROPERTY(Config, EditAnywhere, Category = "Minimap")
	float MinimapKnightDrop = 0.45f;

	/** Width of the roads on it, in metres of the level. */
	UPROPERTY(Config, EditAnywhere, Category = "Minimap")
	float MinimapRoadMeters = 15.f;

	/** How fast it turns with the road and changes colour between zones (higher = quicker). */
	UPROPERTY(Config, EditAnywhere, Category = "Minimap")
	float MinimapEase = 5.f;

	UPROPERTY(Config, EditAnywhere, Category = "Minimap", meta = (TitleProperty = "Model"))
	TArray<FMinimapScenery> MinimapScenery;
};
