// Track tunables: the solid ground, distance signs and best flag, and the zones (name, mood) and dust
// colours along the way. What stands where is not here: that is the map, /Game/Maps/L_Castle.
// Project Settings > Knight Fling > Track.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingTrackSettings.generated.h"

class AFlingRoad;

/** A stretch of the game the player knows by name: its rules and its mood. */
USTRUCT(BlueprintType)
struct FTrackZone
{
	GENERATED_BODY()

	/** Shown on the banner when the knight enters the zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FText DisplayName;

	/** The road the zone is on, by its Road Id. None = the main road. A side road with no zones of its own keeps
	 *  the zone it turned off from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FName Road;

	/** Distance from the road's start where the zone begins, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	float StartMeters = 0.f;

	/** Sky, haze and tint: a row in Project Settings > Visuals > Moods. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FName Mood;

	/** The ground beside the road on the minimap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FLinearColor MapColor = FLinearColor::White;
};

/** Colour of the dust landings kick up from StartMeters to the next row. */
USTRUCT(BlueprintType)
struct FTrackDust
{
	GENERATED_BODY()

	/** The road this ground is on, by its Road Id. None = the main road. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dust")
	FName Road;

	/** Distance from the road's start where this ground begins, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dust")
	float StartMeters = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dust")
	FLinearColor Color = FLinearColor::White;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Track"))
class KNIGHTFLING_API UFlingTrackSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingTrackSettings();

	/** Index of the zone at a distance along a road, in cm (the last zone that starts at or before it). */
	int32 GetZoneIndexAt(const AFlingRoad* Road, float AlongRoad) const;

	const FTrackZone& GetZone(int32 Index) const;

	/** Colour of the dust a landing at a distance along a road, in cm, kicks up. */
	FLinearColor GetDustColorAt(const AFlingRoad* Road, float AlongRoad) const;

	/** Half the size of the solid ground kept under the knight, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	float GroundHalfSize = 12000.f;

	/** Where the best-distance flag stands, in cm from the middle of the lane (positive = right). */
	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	float BestFlagY = 330.f;

	/** Height of the text on distance signs, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	float SignTextSize = 54.f;

	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	FLinearColor SignTextColor;

	/** In order of StartMeters on each road. The main road's first zone must start at 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones", meta = (TitleProperty = "DisplayName"))
	TArray<FTrackZone> Zones;

	/** In order of StartMeters on each road. The main road's first row must start at 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<FTrackDust> Dust;
};
