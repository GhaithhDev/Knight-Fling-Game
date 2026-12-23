#include "Settings/FlingTrackSettings.h"

#include "Settings/FlingColor.h"

namespace
{
	FTrackZone MakeZone(const TCHAR* Name, float StartMeters, FName Mood)
	{
		FTrackZone Zone;
		Zone.DisplayName = FText::FromString(Name);
		Zone.StartMeters = StartMeters;
		Zone.Mood = Mood;
		return Zone;
	}

	FTrackDust MakeDust(float StartMeters, const TCHAR* Color)
	{
		FTrackDust Result;
		Result.StartMeters = StartMeters;
		Result.Color = FlingColor::Hex(Color);
		return Result;
	}

	/** The last row that starts at or before a distance; rows are in order of StartMeters. */
	template <typename T>
	int32 FindRowAt(const TArray<T>& Rows, float Meters)
	{
		int32 Found = 0;
		for (int32 Index = 0; Index < Rows.Num(); ++Index)
		{
			if (Rows[Index].StartMeters <= Meters)
			{
				Found = Index;
			}
		}
		return Found;
	}
}

UFlingTrackSettings::UFlingTrackSettings()
{
	SignTextColor = FlingColor::Hex(TEXT("#392A25"));

	Zones = {
		MakeZone(TEXT("The Courtyard"), 0.f, TEXT("Courtyard")),
		MakeZone(TEXT("The Barracks"), 250.f, TEXT("Barracks")),
		MakeZone(TEXT("Dragon Road"), 550.f, TEXT("DragonRoad")),
	};

	Dust = {
		MakeDust(0.f, TEXT("#E2D3A8")),
		MakeDust(100.f, TEXT("#EAD8B4")),
		MakeDust(250.f, TEXT("#C9BFB6")),
		MakeDust(550.f, TEXT("#B79A92")),
	};
}

int32 UFlingTrackSettings::GetZoneIndexAt(float Meters) const
{
	return FindRowAt(Zones, Meters);
}

const FTrackZone& UFlingTrackSettings::GetZone(int32 Index) const
{
	static const FTrackZone Empty;
	return Zones.IsValidIndex(Index) ? Zones[Index] : Empty;
}

FLinearColor UFlingTrackSettings::GetDustColorAt(float Meters) const
{
	const int32 Index = FindRowAt(Dust, Meters);
	return Dust.IsValidIndex(Index) ? Dust[Index].Color : FLinearColor::White;
}
