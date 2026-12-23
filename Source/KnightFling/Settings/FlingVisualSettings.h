// Visual tunables: where the art lives, the ink and cel look (PP_Ink), the sun, and each zone's mood
// (tints, haze, sky colours and backdrop). Values follow Docs/ArtReference/Knight-Fling-Art-Guide.pdf.
// Project Settings > Knight Fling > Visuals.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingVisualSettings.generated.h"

class UMaterialInterface;
class UMaterialParameterCollection;
class UStaticMesh;
class UTexture2D;

/** The colours of the air and sky in one zone. The environment blends between them as the knight travels. */
USTRUCT(BlueprintType)
struct FZoneMood
{
	GENERATED_BODY()

	/** Multiplies every lit surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor ZoneTint = FLinearColor::White;

	/** Colour distant things fade toward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor HazeColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor SkyTop = FLinearColor::Blue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor SkyHorizon = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor CloudLight = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FLinearColor CloudShade = FLinearColor::Gray;

	/** Model on the horizon (hills, crags). It rises into place as the mood comes in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FName Backdrop;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Visuals"))
class KNIGHTFLING_API UFlingVisualSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingVisualSettings();

	/** Mesh for a model: its override, or SM_<Name> in MeshFolder. */
	TSoftObjectPtr<UStaticMesh> GetMeshPath(FName ModelName) const;

	TSoftObjectPtr<UTexture2D> GetPicturePath(FName PictureName) const;

	/** The mood called Name, or a plain one. */
	const FZoneMood& GetMood(FName Name) const;

	/** Folder holding the SM_<Name> meshes made by SourceArt. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	FString MeshFolder = TEXT("/Game/Art/Meshes");

	/** Folder holding the UI_<Name> pictures the maps and the HUD draw, also made by SourceArt. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	FString PictureFolder = TEXT("/Game/Art/Pictures");

	/** Swap any model for a hand-made mesh here, by model name; no code or data has to change. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TMap<FName, TSoftObjectPtr<UStaticMesh>> MeshOverrides;

	/** Lit cel material, used here to tint debris. Meshes already reference it. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TSoftObjectPtr<UMaterialInterface> ToonMaterial;

	/** Vector parameter on ToonMaterial that multiplies its colour. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	FName TintParameter = TEXT("Tint");

	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TSoftObjectPtr<UMaterialInterface> SkyMaterial;

	/** Post-process that draws the cel tones, haze, outlines and paper grain. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TSoftObjectPtr<UMaterialInterface> InkMaterial;

	/** Parameter collection holding the current mood's colours. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TSoftObjectPtr<UMaterialParameterCollection> ArtCollection;

	/** Engine sphere the sky is painted on, and its radius in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Art")
	TSoftObjectPtr<UStaticMesh> SkyMesh;

	UPROPERTY(Config, EditAnywhere, Category = "Art")
	float SkyRadius = 400000.f;

	/** Light levels where a surface steps from shade to middle (X) and middle to lit (Y). 1 = facing the sun. */
	UPROPERTY(Config, EditAnywhere, Category = "Cel Shading")
	FVector2D ToneSteps = FVector2D(0.12f, 0.5f);

	/** Width of the blend at each step (0 = razor sharp). */
	UPROPERTY(Config, EditAnywhere, Category = "Cel Shading")
	float ToneSoftness = 0.025f;

	/** What a surface's colour is multiplied by in shade, and in the middle tone. */
	UPROPERTY(Config, EditAnywhere, Category = "Cel Shading")
	FLinearColor ShadeTone = FLinearColor(0.43f, 0.36f, 0.40f);

	UPROPERTY(Config, EditAnywhere, Category = "Cel Shading")
	FLinearColor MiddleTone = FLinearColor(0.80f, 0.73f, 0.73f);

	/** How much coloured light (torches) tints what it falls on, 0 to 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Cel Shading")
	float LightHue = 0.75f;

	/** Outline half-width, in pixels at 1080p. */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	float InkWidth = 1.f;

	/** Outline width on the knight, as a multiple of InkWidth. */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	float HeroInk = 1.5f;

	/** Strength of the lines inside a shape (creases and colour changes), 0 to 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	float CreaseInk = 0.85f;

	/** Outline colour; alpha is its opacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	FLinearColor InkColor;

	/** Distance from the camera where outlines start to fade, and where they are gone, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	FVector2D InkFade = FVector2D(9000.f, 32000.f);

	/** Strength of the paper grain over the whole picture (0.1 = up to 5% lighter or darker). */
	UPROPERTY(Config, EditAnywhere, Category = "Ink")
	float GrainStrength = 0.10f;

	/** Distance where haze starts and where it is thickest, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Haze")
	FVector2D HazeRange = FVector2D(7000.f, 42000.f);

	/** Haze at its thickest, 0 to 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Haze")
	float HazeMax = 0.6f;

	/** Direction the sun shines: down, away from the camera and to the right, so backs are lit and the
	 *  knight's shadow falls just ahead of him. */
	UPROPERTY(Config, EditAnywhere, Category = "Lighting")
	FRotator SunRotation = FRotator(-52.f, 32.f, 0.f);

	/** Sun strength. The cel tones divide by it, so it only changes how torches compare to the sun. */
	UPROPERTY(Config, EditAnywhere, Category = "Lighting")
	float SunIntensity = 3.1416f;

	/** Farthest shadow from the camera, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Lighting")
	float ShadowDistance = 20000.f;

	/** Zone moods by name (Project Settings > Track > Zones refer to them). */
	UPROPERTY(Config, EditAnywhere, Category = "Moods")
	TMap<FName, FZoneMood> Moods;

	/** Distance over which one zone's mood blends into the next, in metres. */
	UPROPERTY(Config, EditAnywhere, Category = "Moods")
	float MoodBlendMeters = 25.f;

	/** How far below the horizon a backdrop waits before its mood comes in, in cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Moods")
	float BackdropSink = 32000.f;
};
