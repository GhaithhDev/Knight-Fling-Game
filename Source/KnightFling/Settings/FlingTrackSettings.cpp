#include "Settings/FlingTrackSettings.h"

#include "Core/FlingUnits.h"
#include "Road/FlingJunction.h"
#include "Road/FlingRoad.h"
#include "Settings/FlingColor.h"

namespace
{
	FTrackZone MakeZone(const TCHAR* Name, float StartMeters, FName Mood, const TCHAR* MapColor)
	{
		FTrackZone Zone;
		Zone.DisplayName = FText::FromString(Name);
		Zone.StartMeters = StartMeters;
		Zone.Mood = Mood;
		Zone.MapColor = FlingColor::Hex(MapColor);
		return Zone;
	}

	FTrackDust MakeDust(float StartMeters, const TCHAR* Color)
	{
		FTrackDust Result;
		Result.StartMeters = StartMeters;
		Result.Color = FlingColor::Hex(Color);
		return Result;
	}

	/** The last row that starts at or before a distance along a road, in cm. A road with no row that early
	 *  uses what the road it turned off had at the junction. */
	template <typename T>
	int32 FindRowAt(const TArray<T>& Rows, const AFlingRoad* Road, float AlongRoad)
	{
		const bool bSideRoad = Road && Road->GetStart();
		const FName RoadId = bSideRoad ? Road->GetRoadId() : NAME_None;
		int32 Found = INDEX_NONE;
		for (int32 Index = 0; Index < Rows.Num(); ++Index)
		{
			if (Rows[Index].Road == RoadId && (Found == INDEX_NONE || Rows[Index].StartMeters <= AlongRoad / FlingUnits::CmPerMeter))
			{
				Found = Index;
			}
		}
		if (Found == INDEX_NONE && bSideRoad)
		{
			return FindRowAt(Rows, Road->GetStart()->GetRoad(), Road->GetStart()->GetDistance());
		}
		return FMath::Max(Found, 0);
	}
}

UFlingTrackSettings::UFlingTrackSettings()
{
	SignTextColor = FlingColor::Hex(TEXT("#392A25"));

	Zones = {
		MakeZone(TEXT("The Courtyard"), 0.f, TEXT("Courtyard"), TEXT("#B4BD72")),
		MakeZone(TEXT("The Barracks"), 250.f, TEXT("Barracks"), TEXT("#8E91A6")),
		MakeZone(TEXT("Dragon Road"), 550.f, TEXT("DragonRoad"), TEXT("#8A7080")),
		MakeZone(TEXT("Watchtower Hill"), 0.f, TEXT("Courtyard"), TEXT("#B4BD72")),
	};
	Zones.Last().Road = TEXT("WatchtowerHill");

	Dust = {
		MakeDust(0.f, TEXT("#E2D3A8")),
		MakeDust(100.f, TEXT("#EAD8B4")),
		MakeDust(250.f, TEXT("#C9BFB6")),
		MakeDust(550.f, TEXT("#B79A92")),
	};
}

int32 UFlingTrackSettings::GetZoneIndexAt(const AFlingRoad* Road, float AlongRoad) const
{
	return FindRowAt(Zones, Road, AlongRoad);
}

const FTrackZone& UFlingTrackSettings::GetZone(int32 Index) const
{
	static const FTrackZone Empty;
	return Zones.IsValidIndex(Index) ? Zones[Index] : Empty;
}

FLinearColor UFlingTrackSettings::GetDustColorAt(const AFlingRoad* Road, float AlongRoad) const
{
	const int32 Index = FindRowAt(Dust, Road, AlongRoad);
	return Dust.IsValidIndex(Index) ? Dust[Index].Color : FLinearColor::White;
}
