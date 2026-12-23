#include "UI/FlingMapSheet.h"

#include "Settings/FlingMapSettings.h"

namespace
{
	/** The parchment looks the same every time it opens. */
	constexpr int32 SheetSeed = 4;

	/** Points laid between two of the main road's points in the settings, and along the finished line. */
	constexpr int32 StepsPerBend = 16;
	constexpr int32 LinePoints = 160;

	/** How many points of the finished line to either side decide which way it runs. */
	constexpr int32 TurnReach = 8;

	/** Name of a side road: this far above the treasure at its end, in pixels. */
	constexpr float EndLabelLift = 26.f;

	/** A best run this close to a road's end, in metres, reached it: the chest says so, not a flag. */
	constexpr float EndReachMeters = 5.f;

	/** Width of the cloud picture for a height of 1. */
	constexpr float CloudWide = 1.6f;

	/** The same number of points, evenly spaced along the line. */
	TArray<FVector2f> SpaceEvenly(const TArray<FVector2f>& Line, int32 Count, float& OutLength)
	{
		TArray<float> Travelled = { 0.f };
		for (int32 Index = 1; Index < Line.Num(); ++Index)
		{
			Travelled.Add(Travelled.Last() + FVector2f::Distance(Line[Index - 1], Line[Index]));
		}
		OutLength = Travelled.Last();
		TArray<FVector2f> Even;
		int32 Index = 1;
		for (int32 Step = 0; Step < Count; ++Step)
		{
			const float At = OutLength * Step / (Count - 1);
			while (Index < Line.Num() - 1 && Travelled[Index] < At)
			{
				++Index;
			}
			const float Gap = FMath::Max(Travelled[Index] - Travelled[Index - 1], UE_KINDA_SMALL_NUMBER);
			Even.Add(FMath::Lerp(Line[Index - 1], Line[Index], FMath::Clamp((At - Travelled[Index - 1]) / Gap, 0.f, 1.f)));
		}
		return Even;
	}
}

FFlingMapSheet::FFlingMapSheet(const FFlingChart& Chart)
{
	const FFlingChartRoad* Main = Chart.FindRoad(NAME_None);
	if (!Main || Main->Points.Num() < 2 || GetDefault<UFlingMapSettings>()->MainRoadLine.Num() < 2)
	{
		return;
	}
	MainWorld = Main->Points;
	MainMeters = FMath::Max(Main->LengthMeters, 1.f);
	BendMainRoad();

	for (int32 Index = Chart.Roads.Num() - 1; Index >= 0; --Index)
	{
		if (Chart.Roads[Index].bFound)
		{
			AddRoad(Chart.Roads[Index]);
		}
	}
	for (const FVector2f& Point : Chart.Way)
	{
		Way.Add(ToSheet(Point));
	}
	AddLandmarks(Chart);

	FRandomStream Random(SheetSeed);
	AddScatter(Random);
	Pictures.StableSort([](const FFlingSheetPicture& A, const FFlingSheetPicture& B) { return A.Foot.Y < B.Foot.Y; });
	for (const FFlingChartRoad& Road : Chart.Roads)
	{
		if (Road.bFound)
		{
			AddClouds(Road, Random);
		}
	}
	const float ClearGap = GetDefault<UFlingMapSettings>()->CloudHeight * CloudWide * 0.5f;
	Clouds.RemoveAll([this, ClearGap](const FFlingSheetPicture& Cloud)
	{
		const FVector2f Middle = Cloud.Foot - FVector2f(0.f, Cloud.Height * 0.5f);
		return KnownSpots.ContainsByPredicate([&Middle, ClearGap](const FVector2f& Spot) { return FVector2f::DistSquared(Spot, Middle) < FMath::Square(ClearGap); });
	});
	Clouds.StableSort([](const FFlingSheetPicture& A, const FFlingSheetPicture& B) { return A.Foot.Y < B.Foot.Y; });
}

void FFlingMapSheet::BendMainRoad()
{
	const TArray<FVector2D>& Bends = GetDefault<UFlingMapSettings>()->MainRoadLine;
	const auto Bend = [&Bends](int32 Index) { return FVector2f(Bends[FMath::Clamp(Index, 0, Bends.Num() - 1)]); };
	TArray<FVector2f> Line;
	for (int32 Index = 0; Index < Bends.Num() - 1; ++Index)
	{
		const FVector2f FromTangent = (Bend(Index + 1) - Bend(Index - 1)) * 0.5f;
		const FVector2f ToTangent = (Bend(Index + 2) - Bend(Index)) * 0.5f;
		for (int32 Step = 0; Step < StepsPerBend; ++Step)
		{
			Line.Add(FMath::CubicInterp(Bend(Index), FromTangent, Bend(Index + 1), ToTangent, static_cast<float>(Step) / StepsPerBend));
		}
	}
	Line.Add(Bend(Bends.Num() - 1));
	MainLine = SpaceEvenly(Line, LinePoints, MainLineLength);
}

FVector2f FFlingMapSheet::GetMainPoint(float Share, FVector2f& OutAlong) const
{
	const float Step = FMath::Clamp(Share, 0.f, 1.f) * (MainLine.Num() - 1);
	const int32 Index = FMath::Min(FMath::FloorToInt(Step), MainLine.Num() - 2);
	// Looks well to both sides and blends from point to point: a side road is far out, where a small turn of
	// this line moves it a lot.
	const auto GetAlong = [this](int32 At)
	{
		return (MainLine[FMath::Min(At + TurnReach, MainLine.Num() - 1)] - MainLine[FMath::Max(At - TurnReach, 0)]).GetSafeNormal();
	};
	OutAlong = FMath::Lerp(GetAlong(Index), GetAlong(Index + 1), Step - Index).GetSafeNormal();
	const float Past = Share - FMath::Clamp(Share, 0.f, 1.f);
	return FMath::Lerp(MainLine[Index], MainLine[Index + 1], Step - Index) + OutAlong * Past * MainLineLength;
}

FVector2f FFlingMapSheet::ToSheet(const FVector2f& WorldMeters) const
{
	if (MainLine.IsEmpty())
	{
		return FVector2f::ZeroVector;
	}
	// How far along the main road the spot is, and how far to its side.
	int32 Nearest = 0;
	for (int32 Index = 1; Index < MainWorld.Num(); ++Index)
	{
		if (FVector2f::DistSquared(MainWorld[Index], WorldMeters) < FVector2f::DistSquared(MainWorld[Nearest], WorldMeters))
		{
			Nearest = Index;
		}
	}
	const FVector2f Forward = (MainWorld[FMath::Min(Nearest + 1, MainWorld.Num() - 1)] - MainWorld[FMath::Max(Nearest - 1, 0)]).GetSafeNormal();
	const FVector2f Off = WorldMeters - MainWorld[Nearest];
	const float Meters = Nearest * FFlingChart::PointGap + FVector2f::DotProduct(Off, Forward);
	const float Side = FVector2f::DotProduct(Off, FVector2f(-Forward.Y, Forward.X));

	// On the screen Y points down, so turning the line a quarter clockwise is also "to the right".
	FVector2f Along;
	const FVector2f Spot = GetMainPoint(Meters / MainMeters, Along);
	const float PixelsPerMeter = MainLineLength / MainMeters;
	return Spot + FVector2f(-Along.Y, Along.X) * Side * PixelsPerMeter * GetDefault<UFlingMapSettings>()->SideStretch;
}

void FFlingMapSheet::AddRoad(const FFlingChartRoad& Road)
{
	FFlingSheetRoad& Added = Roads.AddDefaulted_GetRef();
	Added.bMain = Road.Id.IsNone();
	for (float Meters = 0.f; Meters <= Road.LengthMeters; Meters += FFlingChart::PointGap)
	{
		Added.Line.Add(ToSheet(Road.GetPoint(Meters)));
		if (Meters <= Road.KnownMeters)
		{
			KnownSpots.Add(Added.Line.Last());
		}
	}
	RoadSpots.Append(Added.Line);
	if (Road.BestMeters > 0.f && Road.BestMeters < Road.LengthMeters - EndReachMeters)
	{
		Flags.Add({ TEXT("Flag"), ToSheet(Road.GetPoint(Road.BestMeters)), GetDefault<UFlingMapSettings>()->FlagHeight });
	}
}

void FFlingMapSheet::AddLandmarks(const FFlingChart& Chart)
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	for (const FMapLandmark& Landmark : S->Landmarks)
	{
		const FFlingChartRoad* Road = Chart.FindRoad(Landmark.Road);
		const bool bReached = Road && Road->bFound && Landmark.Meters <= Road->KnownMeters + S->CloudMarginMeters;
		if (!bReached && !(Road && Landmark.bAlwaysShown))
		{
			continue;
		}
		const FVector2f Spot = ToSheet(Road->GetPoint(FMath::Min(Landmark.Meters, Road->LengthMeters)));
		if (!Landmark.Picture.IsNone())
		{
			Pictures.Add({ Landmark.Picture, Spot + FVector2f(Landmark.Offset), Landmark.Height });
		}
		if (!Landmark.Label.IsEmpty())
		{
			Labels.Add({ Landmark.Label, Spot + FVector2f(Landmark.LabelOffset) });
		}
	}

	// Every side road ends at its treasure and carries its own name.
	for (const FFlingChartRoad& Road : Chart.Roads)
	{
		if (Road.bFound && Road.EndReason == ERunEndReason::ReachedRoadEnd)
		{
			const FVector2f End = ToSheet(Road.GetPoint(Road.LengthMeters)) + FVector2f(0.f, S->ChestHeight * 0.4f);
			Pictures.Add({ TEXT("Chest"), End, S->ChestHeight });
			Labels.Add({ Road.Name, End - FVector2f(0.f, S->ChestHeight + EndLabelLift) });
		}
	}
}

void FFlingMapSheet::AddClouds(const FFlingChartRoad& Road, FRandomStream& Random)
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const float MetersPerPixel = MainMeters / MainLineLength;
	const float GapMeters = S->CloudGap * MetersPerPixel;
	const float From = Road.KnownMeters + S->CloudMarginMeters;
	float Side = 1.f;
	for (float Meters = Road.LengthMeters; Meters >= From; Meters -= GapMeters)
	{
		const FVector2f Spot = ToSheet(Road.GetPoint(Meters));
		for (const float Reach : { 0.15f, -0.9f })
		{
			const float Height = S->CloudHeight * Random.FRandRange(0.8f, 1.15f);
			const FVector2f Jitter(Random.FRandRange(-0.35f, 0.35f) * S->CloudGap, Side * Reach * S->CloudSpread + Random.FRandRange(-14.f, 14.f));
			Clouds.Add({ TEXT("Cloud"), Spot + Jitter + FVector2f(0.f, Height * 0.5f), Height });
		}
		Side = -Side;
	}
}

void FFlingMapSheet::AddScatter(FRandomStream& Random)
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	for (const FMapScatter& Row : S->Scatter)
	{
		for (int32 Index = 0; Index < Row.Count; ++Index)
		{
			const FVector2f Spot(Random.FRandRange(Row.From.X, Row.To.X), Random.FRandRange(Row.From.Y, Row.To.Y));
			const float Height = Row.Height * Random.FRandRange(0.75f, 1.25f);
			// Neither its foot nor its top may lie on something.
			if (IsClear(Spot, S->ScatterClearance) && IsClear(Spot - FVector2f(0.f, Height), S->ScatterClearance * 0.6f))
			{
				Pictures.Add({ Row.Picture, Spot, Height });
			}
		}
	}
}

bool FFlingMapSheet::IsClear(const FVector2f& Spot, float Gap) const
{
	const auto IsNear = [&Spot, Gap](const FVector2f& Other) { return FVector2f::DistSquared(Spot, Other) < FMath::Square(Gap); };
	if (RoadSpots.ContainsByPredicate(IsNear))
	{
		return false;
	}
	// Big pictures keep more room round them, measured from their middle.
	return !Pictures.ContainsByPredicate([&Spot, Gap](const FFlingSheetPicture& Picture)
	{
		const float Reach = FMath::Max(Gap, Picture.Height * 0.75f);
		return FVector2f::DistSquared(Spot, Picture.Foot - FVector2f(0.f, Picture.Height * 0.3f)) < FMath::Square(Reach);
	});
}
