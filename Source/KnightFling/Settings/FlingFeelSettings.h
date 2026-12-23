// Feel tunables: named presets (freeze, slow motion, shake, FOV kick, sound) that gameplay plays by
// name, named debris burst styles, and named pulses (one
// drawn shape that flashes, grows and vanishes). Project Settings > Knight Fling > Feel.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingFeelSettings.generated.h"

class USoundBase;

/** Everything one moment does to the screen and speakers at once. */
USTRUCT(BlueprintType)
struct FFeelPreset
{
	GENERATED_BODY()

	/** Hit-stop: how long the game freezes, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float FreezeSeconds = 0.f;

	/** Game speed during slow motion (0.3 = 30% speed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float SlowMoScale = 1.f;

	/** How long slow motion lasts, in real seconds. 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float SlowMoSeconds = 0.f;

	/** Camera shake added (0 to 1; shake strength is this squared). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float Trauma = 0.f;

	/** Field of view kick, in degrees (negative zooms in). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float FovKickDegrees = 0.f;

	/** Pulse shown at the moment (a row in Pulses). None = nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FName Pulse;

	/** Sound played at the moment. Empty = silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TSoftObjectPtr<USoundBase> Sound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	float Volume = 1.f;

	/** Random pitch range (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	FVector2D PitchRange = FVector2D(0.95f, 1.05f);

	/** Played again within StreakSeconds, each repeat sounds this many semitones higher (a run of coins). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	float StreakSemitones = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	float StreakSeconds = 0.8f;

	/** Repeats after which the pitch stops climbing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	int32 StreakMax = 12;

	/** Semitones added at full intensity (the catapult's ratchet winding up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	float IntensitySemitones = 0.f;
};

/** A burst of little physics pieces (dust, splinters, sparkles). */
USTRUCT(BlueprintType)
struct FBurstStyle
{
	GENERATED_BODY()

	/** Model of each piece (about 100 cm across, scaled to Size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	FName Model;

	/** Pieces per burst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	int32 Count = 10;

	/** Launch speed of each piece, in cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float Speed = 600.f;

	/** Random spread of the speed (0.4 = 40% either way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float SpeedJitter = 0.4f;

	/** How much the pieces favour going up (0 = all directions, 1 = mostly up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float UpBias = 0.6f;

	/** Push out to the left and right of the lane (0 = none, 1 = mostly sideways), so the view ahead clears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float SideBias = 0.f;

	/** Size of each piece, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float Size = 20.f;

	/** Random spread of the size (0.4 = 40% either way). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float SizeJitter = 0.4f;

	/** Seconds before a piece shrinks away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Burst")
	float Lifetime = 1.f;
};

/** One drawn shape that grows from StartScale to EndScale and is gone: a dust ring, a sword stroke. */
USTRUCT(BlueprintType)
struct FPulseStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	FName Model;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	FVector StartScale = FVector::OneVector;

	/** An axis that ends at 0 thins the shape away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	FVector EndScale = FVector::OneVector;

	/** Position and turn from the spot it plays at, in cm and degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	FVector Offset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	FRotator Rotation = FRotator::ZeroRotator;

	/** How long it lasts, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pulse")
	float Seconds = 0.3f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Feel"))
class KNIGHTFLING_API UFlingFeelSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingFeelSettings();

	UPROPERTY(Config, EditAnywhere, Category = "Presets")
	TMap<FName, FFeelPreset> Presets;

	UPROPERTY(Config, EditAnywhere, Category = "Bursts")
	TMap<FName, FBurstStyle> Bursts;

	UPROPERTY(Config, EditAnywhere, Category = "Pulses")
	TMap<FName, FPulseStyle> Pulses;

	/** Most debris pieces alive at once; bursts past this are trimmed. */
	UPROPERTY(Config, EditAnywhere, Category = "Bursts")
	int32 MaxDebrisPieces = 160;

	/** Game speed while frozen by hit-stop (0.02 = nearly stopped). */
	UPROPERTY(Config, EditAnywhere, Category = "Time")
	float FreezeTimeDilation = 0.02f;

	/** How fast camera shake fades, in trauma per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Camera")
	float TraumaDecayPerSecond = 1.6f;

	/** How fast a FOV kick settles back (higher = faster). */
	UPROPERTY(Config, EditAnywhere, Category = "Camera")
	float FovKickRecoverSharpness = 7.f;

private:
	void AddSounds();
};
