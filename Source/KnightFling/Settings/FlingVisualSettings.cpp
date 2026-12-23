#include "Settings/FlingVisualSettings.h"

#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Settings/FlingColor.h"

namespace
{
	template <typename T>
	TSoftObjectPtr<T> Asset(const TCHAR* Path)
	{
		return TSoftObjectPtr<T>(FSoftObjectPath(Path));
	}

	FZoneMood MakeMood(const FLinearColor& Tint, const TCHAR* Haze, const TCHAR* SkyTop, const TCHAR* SkyHorizon,
		const TCHAR* CloudLight, const TCHAR* CloudShade, FName Backdrop)
	{
		FZoneMood Mood;
		Mood.ZoneTint = Tint;
		Mood.HazeColor = FlingColor::Hex(Haze);
		Mood.SkyTop = FlingColor::Hex(SkyTop);
		Mood.SkyHorizon = FlingColor::Hex(SkyHorizon);
		Mood.CloudLight = FlingColor::Hex(CloudLight);
		Mood.CloudShade = FlingColor::Hex(CloudShade);
		Mood.Backdrop = Backdrop;
		return Mood;
	}
}

UFlingVisualSettings::UFlingVisualSettings()
{
	ToonMaterial = Asset<UMaterialInterface>(TEXT("/Game/Art/Materials/M_Toon.M_Toon"));
	SkyMaterial = Asset<UMaterialInterface>(TEXT("/Game/Art/Materials/M_Sky.M_Sky"));
	InkMaterial = Asset<UMaterialInterface>(TEXT("/Game/Art/Materials/PP_Ink.PP_Ink"));
	ArtCollection = Asset<UMaterialParameterCollection>(TEXT("/Game/Art/Materials/MPC_Art.MPC_Art"));
	SkyMesh = Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	InkColor = FlingColor::Hex(TEXT("#392A25"), 0.92f);

	Moods.Add(TEXT("Courtyard"), MakeMood(FLinearColor(1.f, 1.f, 1.f), TEXT("#D9CDB4"),
		TEXT("#86A9D3"), TEXT("#FBE3C6"), TEXT("#FFE9CD"), TEXT("#E3CDBB"), TEXT("BackdropHills")));
	Moods.Add(TEXT("Barracks"), MakeMood(FLinearColor(0.92f, 0.94f, 1.05f), TEXT("#4A4C6A"),
		TEXT("#86A9D3"), TEXT("#DCE4EE"), TEXT("#F4F1EA"), TEXT("#C3CDDD"), TEXT("BackdropHills")));
	Moods.Add(TEXT("DragonRoad"), MakeMood(FLinearColor(1.f, 0.86f, 0.88f), TEXT("#8A6A80"),
		TEXT("#6D5A7C"), TEXT("#D08E86"), TEXT("#B493A6"), TEXT("#7E6A86"), TEXT("BackdropCrags")));
}

TSoftObjectPtr<UTexture2D> UFlingVisualSettings::GetPicturePath(FName PictureName) const
{
	const FString Name = FString::Printf(TEXT("UI_%s"), *PictureName.ToString());
	return TSoftObjectPtr<UTexture2D>(FSoftObjectPath(FString::Printf(TEXT("%s/%s.%s"), *PictureFolder, *Name, *Name)));
}

TSoftObjectPtr<UStaticMesh> UFlingVisualSettings::GetMeshPath(FName ModelName) const
{
	if (const TSoftObjectPtr<UStaticMesh>* Override = MeshOverrides.Find(ModelName))
	{
		return *Override;
	}
	const FString Name = FString::Printf(TEXT("SM_%s"), *ModelName.ToString());
	return TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("%s/%s.%s"), *MeshFolder, *Name, *Name)));
}

const FZoneMood& UFlingVisualSettings::GetMood(FName Name) const
{
	static const FZoneMood Plain;
	const FZoneMood* Mood = Moods.Find(Name);
	return Mood ? *Mood : Plain;
}
