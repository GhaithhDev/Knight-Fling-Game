// Track tunables: the solid ground, distance signs and best flag, and the zones (name, mood) and dust
// colours along the way. What stands where is not here: that is the map, /Game/Maps/L_Castle.
// Project Settings > Knight Fling > Track.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingTrackSettings.generated.h"

/** A stretch of the game the player knows by name: its rules and its mood. */
USTRUCT(BlueprintType)
struct FTrackZone
{
	GENERATED_BODY()

	/** Shown on the banner when the knight enters the zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FText DisplayName;

	/** Distance from the catapult where the zone begins, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	float StartMeters = 0.f;

	/** Sky, haze and tint: a row in Project Settings > Visuals > Moods. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone")
	FName Mood;
};

/** Colour of the dust landings kick up from StartMeters to the next row. */
USTRUCT(BlueprintType)
struct FTrackDust
{
	GENERATED_BODY()

	/** Distance where this ground begins, in metres. */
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

	/** Index of the zone at a distance (the last zone that starts at or before it). */
	int32 GetZoneIndexAt(float Meters) const;

	const FTrackZone& GetZone(int32 Index) const;

	/** Colour of the dust a landing at this distance kicks up. */
	FLinearColor GetDustColorAt(float Meters) const;

	/** Half the width of the solid ground, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	float GroundHalfWidth = 5000.f;

	/** Where the solid ground begins and ends, in metres from the catapult. It reaches past both ends of the
	 *  castle, so nothing falls off. Stretch it when the map grows. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	float GroundStartMeters = -200.f;

	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	float GroundEndMeters = 1000.f;

	/** Where the best-distance flag stands, in cm from the middle of the lane (positive = right). */
	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	float BestFlagY = 330.f;

	/** Height of the text on distance signs, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	float SignTextSize = 54.f;

	UPROPERTY(Config, EditAnywhere, Category = "Signs")
	FLinearColor SignTextColor;

	/** In order of StartMeters. The first zone must start at 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Zones", meta = (TitleProperty = "DisplayName"))
	TArray<FTrackZone> Zones;

	/** In order of StartMeters. The first row must start at 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Ground")
	TArray<FTrackDust> Dust;
};
