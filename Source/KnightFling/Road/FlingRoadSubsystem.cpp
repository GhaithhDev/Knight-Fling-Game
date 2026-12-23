#include "Road/FlingRoadSubsystem.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "KnightFling.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"

namespace
{
	/** Most roads one route may string together; stops a loop of junctions from going on for ever. */
	constexpr int32 MaxPieces = 32;
}

UFlingRoadSubsystem* UFlingRoadSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UFlingRoadSubsystem>() : nullptr;
}

void UFlingRoadSubsystem::BuildRoute(const TMap<FName, FName>& Picks)
{
	Route = FFlingRoute();
	for (TActorIterator<AFlingJunction> It(GetWorld()); It; ++It)
	{
		It->ShowPick(It->GetRoadTurn());
	}
	const AFlingRoad* Road = FindMainRoad();
	if (!Road)
	{
		UE_LOG(LogFling, Warning, TEXT("This level has no main road, so the route is a straight line. Place a Fling Road at the catapult."));
	}
	float From = 0.f;
	for (int32 Count = 0; Road && Count < MaxPieces; ++Count)
	{
		const AFlingRoad* Next = nullptr;
		float To = Road->GetLength();
		for (AFlingJunction* Junction : FindJunctions(*Road))
		{
			const float At = Junction->GetDistance();
			Route.AddJunction(*Junction, Route.GetLength() + At - From);
			const FName Pick = Picks.FindRef(Junction->GetJunctionId());
			const TArray<AFlingRoad*> SideRoads = FindSideRoads(*Junction);
			AFlingRoad* const* Picked = SideRoads.FindByPredicate([Pick](const AFlingRoad* Side) { return Side->GetRoadId() == Pick; });
			Junction->ShowPick(Picked ? (*Picked)->GetTurn() : Junction->GetRoadTurn());
			if (Picked)
			{
				Next = *Picked;
				To = At;
				break;
			}
		}
		Route.AddPiece(*Road, From, To);
		Road = Next;
		From = 0.f;
	}
}

FRotator UFlingRoadSubsystem::GetFacing(const FVector& Location) const
{
	return Route.GetPoint(Route.FindLane(Location).X).GetRotation();
}

AFlingRoad* UFlingRoadSubsystem::FindMainRoad() const
{
	for (TActorIterator<AFlingRoad> It(GetWorld()); It; ++It)
	{
		if (It->IsMainRoad())
		{
			return *It;
		}
	}
	return nullptr;
}

TArray<AFlingRoad*> UFlingRoadSubsystem::FindSideRoads(const AFlingJunction& Junction) const
{
	TArray<AFlingRoad*> Found;
	for (TActorIterator<AFlingRoad> It(GetWorld()); It; ++It)
	{
		if (It->GetStart() == &Junction)
		{
			Found.Add(*It);
		}
	}
	Found.Sort([](const AFlingRoad& A, const AFlingRoad& B) { return A.GetTurn() < B.GetTurn(); });
	return Found;
}

TArray<AFlingJunction*> UFlingRoadSubsystem::FindJunctions(const AFlingRoad& Road) const
{
	TArray<AFlingJunction*> Found;
	for (TActorIterator<AFlingJunction> It(GetWorld()); It; ++It)
	{
		if (It->GetRoad() == &Road)
		{
			Found.Add(*It);
		}
	}
	Found.Sort([](const AFlingJunction& A, const AFlingJunction& B) { return A.GetDistance() < B.GetDistance(); });
	return Found;
}

TArray<AFlingJunction*> UFlingRoadSubsystem::FindAllJunctions() const
{
	TArray<AFlingJunction*> Found;
	for (TActorIterator<AFlingJunction> It(GetWorld()); It; ++It)
	{
		Found.Add(*It);
	}
	Found.Sort([this](const AFlingJunction& A, const AFlingJunction& B)
	{
		return GetDistanceFromCatapult(A.GetRoad(), A.GetDistance()) < GetDistanceFromCatapult(B.GetRoad(), B.GetDistance());
	});
	return Found;
}

const AFlingRoad* UFlingRoadSubsystem::FindNearestRoad(const FVector& Location, float& OutAlongRoad) const
{
	const AFlingRoad* Nearest = nullptr;
	double NearestGap = TNumericLimits<double>::Max();
	OutAlongRoad = Location.X;
	for (TActorIterator<AFlingRoad> It(GetWorld()); It; ++It)
	{
		const float Along = It->FindDistance(Location);
		const double Gap = FVector::DistSquared2D(Location, It->GetPoint(Along).Location);
		if (Gap < NearestGap)
		{
			NearestGap = Gap;
			Nearest = *It;
			OutAlongRoad = Along;
		}
	}
	return Nearest;
}

float UFlingRoadSubsystem::GetDistanceFromCatapult(const AFlingRoad* Road, float AlongRoad) const
{
	float Distance = AlongRoad;
	for (int32 Count = 0; Road && Road->GetStart() && Count < MaxPieces; ++Count)
	{
		Distance += Road->GetStart()->GetDistance();
		Road = Road->GetStart()->GetRoad();
	}
	return Distance;
}
