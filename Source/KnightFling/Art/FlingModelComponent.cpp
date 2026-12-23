#include "Art/FlingModelComponent.h"

#include "Art/FlingArtSubsystem.h"
#include "Engine/World.h"

UFlingModelComponent::UFlingModelComponent()
{
	SetMobility(EComponentMobility::Movable);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
}

UFlingModelComponent* UFlingModelComponent::Create(AActor& Owner, USceneComponent& Parent, FName ModelName, EFlingInk Ink, const FTransform& Relative)
{
	UFlingModelComponent* Model = NewObject<UFlingModelComponent>(&Owner, NAME_None, RF_Transient);
	Model->SetupAttachment(&Parent);
	Model->SetRelativeTransform(Relative);
	Model->RegisterComponent();
	Model->SetModel(ModelName, Ink);
	return Model;
}

void UFlingModelComponent::SetModel(FName ModelName, EFlingInk Ink)
{
	const UWorld* World = GetWorld();
	UFlingArtSubsystem* Art = World ? World->GetSubsystem<UFlingArtSubsystem>() : nullptr;
	SetStaticMesh(Art ? Art->GetMesh(ModelName) : nullptr);
	SetRenderCustomDepth(Ink != EFlingInk::Scenery);
	SetCustomDepthStencilValue(static_cast<int32>(Ink));
}
