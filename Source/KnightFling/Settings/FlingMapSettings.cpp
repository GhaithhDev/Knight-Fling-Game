#include "Settings/FlingMapSettings.h"

#include "Settings/FlingColor.h"

namespace
{
	FMapLandmark MakeLandmark(FName Picture, float Meters, const FVector2D& Offset, float Height, const TCHAR* Label, const FVector2D& LabelOffset)
	{
		FMapLandmark Landmark;
		Landmark.Picture = Picture;
		Landmark.Meters = Meters;
		Landmark.Offset = Offset;
		Landmark.Height = Height;
		Landmark.Label = FText::FromString(Label);
		Landmark.LabelOffset = LabelOffset;
		return Landmark;
	}

	FMapScatter MakeScatter(FName Picture, const FVector2D& From, const FVector2D& To, int32 Count, float Height)
	{
		FMapScatter Result;
		Result.Picture = Picture;
		Result.From = From;
		Result.To = To;
		Result.Count = Count;
		Result.Height = Height;
		return Result;
	}
}

UFlingMapSettings::UFlingMapSettings()
{
	MainRoadColor = FlingColor::Hex(TEXT("#6A4530"));
	SideRoadColor = FlingColor::Hex(TEXT("#D9B684"));

	MainRoadLine = { FVector2D(250, 830), FVector2D(430, 730), FVector2D(660, 780), FVector2D(850, 690), FVector2D(930, 550),
		FVector2D(1110, 500), FVector2D(1290, 590), FVector2D(1480, 570), FVector2D(1620, 460) };

	Landmarks = {
		MakeLandmark(TEXT("Catapult"), 0.f, FVector2D(-70, 30), 130.f, TEXT("Start"), FVector2D(-70, 52)),
		MakeLandmark(TEXT("Gatehouse"), 90.f, FVector2D(-20, -40), 190.f, TEXT("The Courtyard"), FVector2D(-20, -168)),
		MakeLandmark(TEXT("Barracks"), 300.f, FVector2D(110, 170), 190.f, TEXT("The Barracks"), FVector2D(110, 194)),
		MakeLandmark(TEXT("Boulder"), 560.f, FVector2D(-10, -34), 80.f, TEXT("Dragon Road"), FVector2D(-10, -140)),
		MakeLandmark(TEXT("DragonCastle"), 800.f, FVector2D(10, -6), 330.f, TEXT("The Dragon's Tower"), FVector2D(20, -222)),
		MakeLandmark(TEXT("RuinedTower"), 130.f, FVector2D(84, 24), 130.f, TEXT(""), FVector2D::ZeroVector),
	};
	Landmarks[4].bAlwaysShown = true;
	Landmarks[5].Road = TEXT("WatchtowerHill");

	Scatter = {
		MakeScatter(TEXT("Tree"), FVector2D(110, 540), FVector2D(1040, 900), 26, 84.f),
		MakeScatter(TEXT("Tree"), FVector2D(700, 800), FVector2D(1820, 980), 22, 84.f),
		MakeScatter(TEXT("Bush"), FVector2D(110, 520), FVector2D(1040, 980), 18, 38.f),
		MakeScatter(TEXT("Bush"), FVector2D(1040, 760), FVector2D(1820, 980), 10, 38.f),
		MakeScatter(TEXT("Boulder"), FVector2D(700, 520), FVector2D(1820, 980), 10, 36.f),
	};

	const auto Scenery = [](FName Model, FName Picture, float Height)
	{
		FMinimapScenery Row;
		Row.Model = Model;
		Row.Picture = Picture;
		Row.Height = Height;
		return Row;
	};
	MinimapScenery = { Scenery(TEXT("Tree"), TEXT("Tree"), 34.f), Scenery(TEXT("Bush"), TEXT("Bush"), 18.f), Scenery(TEXT("Boulder"), TEXT("Boulder"), 18.f) };
}
