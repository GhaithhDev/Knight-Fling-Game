#include "Road/FlingChart.h"

#include "Core/FlingGameState.h"
#include "Core/FlingUnits.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Progress/FlingProgressSubsystem.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"
#include "Road/FlingRoadSubsystem.h"
#include "Track/FlingObstacle.h"

namespace
{
	FVector2f FlatMeters(const FVector& Location)
	{
		return FVector2f(Location.X, Location.Y) / FlingUnits::CmPerMeter;
	}
}

FVector2f FFlingChartRoad::GetPoint(float Meters) const
{
	if (Points.IsEmpty())
	{
		return FVector2f::ZeroVector;
	}
	const float Step = FMath::Clamp(Meters / FFlingChart::PointGap, 0.f, Points.Num() - 1.f);
	const int32 Index = FMath::FloorToInt(Step);
	return FMath::Lerp(Points[Index], Points[FMath::Min(Index + 1, Points.Num() - 1)], Step - Index);
}

FFlingChart FFlingChart::Survey(const UWorld& World)
{
	FFlingChart Chart;
	for (const bool bMain : { true, false })
	{
		for (TActorIterator<AFlingRoad> It(&World); It; ++It)
		{
			if (It->IsMainRoad() == bMain)
			{
				Chart.AddRoad(**It, World);
			}
		}
	}
	Chart.MarkEnds(World);
	Chart.MarkKnown(World);
	Chart.LayWay(World);
	return Chart;
}

void FFlingChart::AddRoad(const AFlingRoad& Road, const UWorld& World)
{
	FFlingChartRoad& Added = Roads.AddDefaulted_GetRef();
	Added.Id = Road.IsMainRoad() ? NAME_None : Road.GetRoadId();
	Added.Name = Road.GetDisplayName();
	Added.Road = &Road;
	Added.LengthMeters = Road.GetLength() / FlingUnits::CmPerMeter;
	for (int32 Index = 0; Index * PointGap <= Added.LengthMeters; ++Index)
	{
		Added.Points.Add(FlatMeters(Road.GetPoint(Index * PointGap * FlingUnits::CmPerMeter).Location));
	}
}

void FFlingChart::MarkEnds(const UWorld& World)
{
	const UFlingRoadSubsystem* Subsystem = World.GetSubsystem<UFlingRoadSubsystem>();
	for (TActorIterator<AFlingObstacle> It(&World); It; ++It)
	{
		const FObstacleImpact& Impact = It->GetDefinition().Impact;
		if (!Impact.bEndsRun)
		{
			continue;
		}
		float AlongRoad = 0.f;
		FFlingChartRoad* Road = FindRoad(Subsystem->FindNearestRoad(It->GetActorLocation(), AlongRoad));
		if (Road && AlongRoad / FlingUnits::CmPerMeter <= Road->LengthMeters)
		{
			Road->LengthMeters = AlongRoad / FlingUnits::CmPerMeter;
			Road->EndReason = Impact.EndReason;
		}
	}
}

void FFlingChart::MarkKnown(const UWorld& World)
{
	const UFlingRoadSubsystem* Subsystem = World.GetSubsystem<UFlingRoadSubsystem>();
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(&World);
	const AFlingGameState* State = World.GetGameState<AFlingGameState>();
	const FFlingRunStats Run = State ? State->GetRunStats() : FFlingRunStats();
	const auto IsFound = [Progress, &Run](const AFlingJunction& Junction)
	{
		return Run.FoundJunctions.Contains(Junction.GetJunctionId()) || (Progress && Progress->IsJunctionUnlocked(Junction.GetJunctionId()));
	};

	for (FFlingChartRoad& Road : Roads)
	{
		// Records count from the catapult; the map needs them along the road itself.
		const float StartMeters = Subsystem->GetDistanceFromCatapult(Road.Road.Get(), 0.f) / FlingUnits::CmPerMeter;
		const float Best = Progress ? Progress->GetBestDistance(Road.Id) : 0.f;
		const float ThisRun = Run.RoadId == Road.Id ? Run.DistanceMeters : 0.f;
		Road.BestMeters = FMath::Clamp(Best - StartMeters, 0.f, Road.LengthMeters);
		Road.KnownMeters = FMath::Clamp(FMath::Max(Best, ThisRun) - StartMeters, 0.f, Road.LengthMeters);
		Road.bFound = Road.Road->IsMainRoad() || IsFound(*Road.Road->GetStart());
	}
	for (const AFlingJunction* Junction : Subsystem->FindAllJunctions())
	{
		FFlingChartRoad* Road = FindRoad(Junction->GetRoad());
		if (Road && IsFound(*Junction))
		{
			Road->KnownMeters = FMath::Max(Road->KnownMeters, Junction->GetDistance() / FlingUnits::CmPerMeter);
		}
	}
}

void FFlingChart::LayWay(const UWorld& World)
{
	const UFlingProgressSubsystem* Progress = UFlingProgressSubsystem::Get(&World);
	const FFlingRoute Route = World.GetSubsystem<UFlingRoadSubsystem>()->LayRoute(Progress ? Progress->GetRoadPicks() : TMap<FName, FName>());
	const FFlingChartRoad* Last = FindRoad(Route.GetLastRoad());
	if (!Last)
	{
		return;
	}
	const float Length = Route.GetLength() / FlingUnits::CmPerMeter - (Last->Road->GetLength() / FlingUnits::CmPerMeter - Last->LengthMeters);
	for (float Meters = 0.f; Meters <= Length; Meters += PointGap)
	{
		Way.Add(FlatMeters(Route.GetPoint(Meters * FlingUnits::CmPerMeter).Location));
	}
}

const FFlingChartRoad* FFlingChart::FindRoad(FName Id) const
{
	return Roads.FindByPredicate([Id](const FFlingChartRoad& Road) { return Road.Id == Id; });
}

FFlingChartRoad* FFlingChart::FindRoad(const AFlingRoad* Road)
{
	return Road ? Roads.FindByPredicate([Road](const FFlingChartRoad& Each) { return Each.Road == Road; }) : nullptr;
}
