// Finds meshes by model name and UI pictures by picture name (loading each once), and hands out one tinted material per colour, so a
// hundred dust puffs share one. Reads Project Settings > Knight Fling > Visuals.
#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Subsystems/WorldSubsystem.h"

#include "FlingArtSubsystem.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class KNIGHTFLING_API UFlingArtSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The mesh for a model name, or null (with one warning) if there is none. */
	UStaticMesh* GetMesh(FName ModelName);

	/** The picture called Name (UI_<Name>), sized as it was painted. Draws nothing, with one warning, if there is none. */
	const FSlateBrush& GetPicture(FName Name);

	/** The toon material multiplied by Tint. */
	UMaterialInterface* GetTintedMaterial(const FLinearColor& Tint);

private:
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UStaticMesh>> Meshes;

	UPROPERTY(Transient)
	TMap<FName, FSlateBrush> Pictures;

	/** Keyed by the tint packed to 8-bit. */
	UPROPERTY(Transient)
	TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> TintedMaterials;
};
