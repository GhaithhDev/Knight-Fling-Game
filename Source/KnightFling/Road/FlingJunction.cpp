#include "Road/FlingJunction.h"

#include "Art/FlingModelComponent.h"
#include "Art/FlingModelNames.h"
#include "Engine/World.h"
#include "Road/FlingRoad.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingRoadSettings.h"

AFlingJunction::AFlingJunction()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Sign = CreateDefaultSubobject<UFlingModelComponent>(TEXT("Sign"));
	Sign->SetupAttachment(Root);
}

void AFlingJunction::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowPick(RoadTurn);
}

float AFlingJunction::GetDistance() const
{
	return Road ? Road->FindDistance(GetActorLocation()) : 0.f;
}

void AFlingJunction::ShowPick(EFlingTurn Picked)
{
	static const TMap<EFlingTurn, FName> Signs = {
		{ EFlingTurn::Left, FlingModels::SignLeft }, { EFlingTurn::Forward, FlingModels::SignForward }, { EFlingTurn::Right, FlingModels::SignRight } };
	Sign->SetModel(Signs[Picked], EFlingInk::Interactive);

	for (UFlingModelComponent* Barrier : Barriers)
	{
		if (Barrier)
		{
			Barrier->DestroyComponent();
		}
	}
	Barriers.Reset();

	const UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	if (!Roads || !Road)
	{
		return;
	}
	const TArray<AFlingRoad*> SideRoads = Roads->FindSideRoads(*this);
	AFlingRoad* const* PickedSide = SideRoads.FindByPredicate([Picked](const AFlingRoad* Side) { return Side->GetTurn() == Picked; });
	const AFlingRoad& Taken = PickedSide ? **PickedSide : *Road;
	const float TakenFrom = PickedSide ? 0.f : GetDistance();

	if (PickedSide)
	{
		AddBarrier(*Road, GetDistance(), Taken, TakenFrom);
	}
	for (const AFlingRoad* Side : SideRoads)
	{
		if (Side != &Taken)
		{
			AddBarrier(*Side, 0.f, Taken, TakenFrom);
		}
	}
}

void AFlingJunction::AddBarrier(const AFlingRoad& Way, float From, const AFlingRoad& Other, float OtherFrom)
{
	// Where the two roads have parted enough that the boards don't reach into the one he flies along.
	const UFlingRoadSettings* Settings = GetDefault<UFlingRoadSettings>();
	for (float Along = 0.f; Along <= Settings->BarrierMaxDistance; Along += Settings->BarrierStep)
	{
		const FFlingRoadPoint Here = Way.GetPoint(From + Along);
		if (FVector::Dist2D(Here.Location, Other.GetPoint(OtherFrom + Along).Location) >= Settings->BarrierClearance)
		{
			const FTransform InWorld(FRotator(0.f, Here.GetYaw(), 0.f), Here.Location);
			Barriers.Add(UFlingModelComponent::Create(*this, *GetRootComponent(), FlingModels::RoadBarrier, EFlingInk::Interactive,
				InWorld.GetRelativeTransform(GetActorTransform())));
			return;
		}
	}
}
