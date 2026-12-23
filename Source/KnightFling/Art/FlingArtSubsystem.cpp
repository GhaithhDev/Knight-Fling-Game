#include "Art/FlingArtSubsystem.h"

#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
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

const FSlateBrush& UFlingArtSubsystem::GetPicture(FName Name)
{
	if (const FSlateBrush* Cached = Pictures.Find(Name))
	{
		return *Cached;
	}
	FSlateBrush& Brush = Pictures.Add(Name);
	Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
	if (UTexture2D* Texture = GetDefault<UFlingVisualSettings>()->GetPicturePath(Name).LoadSynchronous())
	{
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.SetResourceObject(Texture);
		// As painted: the editor may still be preparing the texture, and says it is square until then.
		const FIntPoint Size = Texture->GetImportedSize();
		Brush.ImageSize = FVector2f(Size.X, Size.Y);
	}
	else
	{
		UE_LOG(LogFling, Warning, TEXT("No picture '%s'. Run SourceArt/unreal/import_art.py."), *Name.ToString());
	}
	return Brush;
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
