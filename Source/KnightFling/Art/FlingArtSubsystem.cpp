#include "Art/FlingArtSubsystem.h"

#include "Engine/StaticMesh.h"
#include "KnightFling.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Settings/FlingVisualSettings.h"

UStaticMesh* UFlingArtSubsystem::GetMesh(FName ModelName)
{
	if (const TObjectPtr<UStaticMesh>* Cached = Meshes.Find(ModelName))
	{
		return *Cached;
	}
	UStaticMesh* Mesh = GetDefault<UFlingVisualSettings>()->GetMeshPath(ModelName).LoadSynchronous();
	if (!Mesh)
	{
		UE_LOG(LogFling, Warning, TEXT("No mesh for model '%s'. Run SourceArt/unreal/import_art.py."), *ModelName.ToString());
	}
	Meshes.Add(ModelName, Mesh);
	return Mesh;
}

UMaterialInterface* UFlingArtSubsystem::GetTintedMaterial(const FLinearColor& Tint)
{
	const uint32 Key = Tint.ToFColor(true).ToPackedARGB();
	if (const TObjectPtr<UMaterialInstanceDynamic>* Cached = TintedMaterials.Find(Key))
	{
		return *Cached;
	}
	const UFlingVisualSettings* Settings = GetDefault<UFlingVisualSettings>();
	UMaterialInterface* Base = Settings->ToonMaterial.LoadSynchronous();
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	Material->SetVectorParameterValue(Settings->TintParameter, Tint);
	TintedMaterials.Add(Key, Material);
	return Material;
}
