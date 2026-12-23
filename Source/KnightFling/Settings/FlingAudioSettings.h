// Audio tunables: overall volumes, the two layers of music and the wind. One-off sounds are set on their
// feel presets instead (Project Settings > Feel). Project Settings > Knight Fling > Audio.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingAudioSettings.generated.h"

class USoundBase;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Audio"))
class KNIGHTFLING_API UFlingAudioSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingAudioSettings();

	/** Volume of every feel preset's sound (0 = silent, 1 = as made). */
	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	float EffectsVolume = 0.8f;

	UPROPERTY(Config, EditAnywhere, Category = "Volume")
	float MusicVolume = 0.45f;

	/** The tune: always playing, looped. */
	UPROPERTY(Config, EditAnywhere, Category = "Music")
	TSoftObjectPtr<USoundBase> MusicTune;

	/** Drums and drone in step with the tune, and exactly as long; they come in while the knight flies. */
	UPROPERTY(Config, EditAnywhere, Category = "Music")
	TSoftObjectPtr<USoundBase> MusicDrums;

	/** The tune's share of its volume outside a flight, so aiming and shopping stay calm. */
	UPROPERTY(Config, EditAnywhere, Category = "Music")
	float CalmShare = 0.7f;

	/** Seconds for a layer to fade in or out. */
	UPROPERTY(Config, EditAnywhere, Category = "Music")
	float FadeSeconds = 0.6f;

	/** Loop that swells with the knight's speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Wind")
	TSoftObjectPtr<USoundBase> WindLoop;

	UPROPERTY(Config, EditAnywhere, Category = "Wind")
	float WindVolume = 0.7f;

	/** Knight speed where the wind is first heard, and where it is loudest, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Wind")
	FVector2D WindSpeed = FVector2D(900.f, 6000.f);

	/** Pitch of the wind at those speeds (1 = as made). */
	UPROPERTY(Config, EditAnywhere, Category = "Wind")
	FVector2D WindPitch = FVector2D(0.75f, 1.35f);
};
