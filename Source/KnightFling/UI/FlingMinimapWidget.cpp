#include "UI/FlingMinimapWidget.h"

#include "Art/FlingArtSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Core/FlingGameState.h"
#include "Core/FlingUnits.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Road/FlingRoadSubsystem.h"
#include "Settings/FlingMapSettings.h"
#include "Settings/FlingTrackSettings.h"
#include "Settings/FlingUISettings.h"
#include "UI/FlingInkPaint.h"

namespace
{
	/** The paper rim and its two ink lines, and the ink beside the roads, in pixels. */
	constexpr float RimWidth = 14.f;
	constexpr float RimInk = 4.f;
	constexpr float RoadInk = 3.f;

	/** Dashes down the middle of a road, in pixels. */
	constexpr float DashLength = 10.f;
	constexpr float DashGap = 9.f;
	constexpr float DashWidth = 3.5f;

	/** Heights of the things that matter, in pixels. */
	constexpr float HelmetHeight = 56.f;
	constexpr float FlagHeight = 48.f;
	constexpr float ChestHeight = 34.f;
	constexpr float CastleHeight = 74.f;

	/** The part of From-To inside a circle round the origin. False when none of it is. */
	bool ClipToCircle(FVector2f& From, FVector2f& To, float Radius)
	{
		const FVector2f Step = To - From;
		const float A = Step.SizeSquared();
		const float B = FVector2f::DotProduct(From, Step);
		const float C = From.SizeSquared() - Radius * Radius;
		const float Root = B * B - A * C;
		if (A <= UE_SMALL_NUMBER || Root <= 0.f)
		{
			return false;
		}
		const float Enter = FMath::Max((-B - FMath::Sqrt(Root)) / A, 0.f);
		const float Leave = FMath::Min((-B + FMath::Sqrt(Root)) / A, 1.f);
		const FVector2f Start = From;
		From = Start + Step * Enter;
		To = Start + Step * Leave;
		return Enter < Leave;
	}
}

void UFlingMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	FindScenery();
	if (AFlingGameState* State = GetFlingState())
	{
		State->OnPhaseChanged.AddDynamic(this, &UFlingMinimapWidget::HandlePhaseChanged);
		HandlePhaseChanged(State->GetPhase(), EFlingPhase::None);
	}
}

void UFlingMinimapWidget::NativeDestruct()
{
	if (AFlingGameState* State = GetFlingState())
	{
		State->OnPhaseChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UFlingMinimapWidget::HandlePhaseChanged(EFlingPhase NewPhase, EFlingPhase OldPhase)
{
	if (NewPhase == EFlingPhase::Aiming)
	{
		Survey();
		Follow(1.f);
	}
}

void UFlingMinimapWidget::Survey()
{
	Chart = FFlingChart::Survey(*GetWorld());
	Marks.Reset();
	const AFlingGameState* State = GetFlingState();
	for (const FFlingChartRoad& Road : Chart.Roads)
	{
		const FVector2f End = Road.GetPoint(Road.LengthMeters);
		if (Road.EndReason == ERunEndReason::ReachedRoadEnd)
		{
			Marks.Add({ TEXT("Chest"), End, ChestHeight });
		}
		else if (Road.EndReason == ERunEndReason::ReachedDemoEnd)
		{
			Marks.Add({ TEXT("DragonCastle"), End, CastleHeight });
		}
		// Only the flag that stands on his way this run, as in the level.
		if (State && Road.Id == State->GetRunStats().RoadId && Road.BestMeters > 0.f)
		{
			Marks.Add({ TEXT("Flag"), Road.GetPoint(Road.BestMeters), FlagHeight });
		}
	}
}

void UFlingMinimapWidget::FindScenery()
{
	Scenery.Reset();
	TMap<FName, const FMinimapScenery*> Rows;
	for (const FMinimapScenery& Row : GetDefault<UFlingMapSettings>()->MinimapScenery)
	{
		Rows.Add(FName(TEXT("SM_") + Row.Model.ToString()), &Row);
	}
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMesh* Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
		if (const FMinimapScenery* const* Row = Mesh ? Rows.Find(Mesh->GetFName()) : nullptr)
		{
			const FVector Location = It->GetActorLocation();
			Scenery.Add({ (*Row)->Picture, FVector2f(Location.X, Location.Y) / FlingUnits::CmPerMeter, (*Row)->Height });
		}
	}
}

void UFlingMinimapWidget::Follow(float Share)
{
	const AFlingGameState* State = GetFlingState();
	const UFlingRoadSubsystem* Roads = UFlingRoadSubsystem::Get(this);
	if (!State || !Roads)
	{
		return;
	}
	const FFlingRoadPoint Point = Roads->GetRoute().GetPoint(State->GetLanePosition().X);
	const FVector Spot = Point.ToWorld(State->GetLanePosition().Y, 0.f);
	Knight = FVector2f(Spot.X, Spot.Y) / FlingUnits::CmPerMeter;
	Forward = FMath::Lerp(Forward, FVector2f(Point.Forward.X, Point.Forward.Y), Share).GetSafeNormal();
	if (Forward.IsZero())
	{
		Forward = FVector2f(Point.Forward.X, Point.Forward.Y);
	}
	Ground = FMath::Lerp(Ground, GetDefault<UFlingTrackSettings>()->GetZone(State->GetZoneIndex()).MapColor, Share);
}

void UFlingMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Follow(1.f - FMath::Exp(-GetDefault<UFlingMapSettings>()->MinimapEase * InDeltaTime));
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2f UFlingMinimapWidget::ToDial(const FVector2f& WorldMeters) const
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const float Radius = S->MinimapSize * 0.5f;
	const FVector2f Off = (WorldMeters - Knight) * (Radius / S->MinimapReachMeters);
	const FVector2f Right(-Forward.Y, Forward.X);
	return FVector2f(FVector2f::DotProduct(Off, Right), Radius * S->MinimapKnightDrop - FVector2f::DotProduct(Off, Forward));
}

int32 UFlingMinimapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Top = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	UFlingArtSubsystem* Art = GetWorld()->GetSubsystem<UFlingArtSubsystem>();
	if (!Art || Chart.Roads.IsEmpty())
	{
		return Top;
	}
	// From here on the middle of the dial is the origin.
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const FVector2f Size(AllottedGeometry.GetLocalSize());
	const FGeometry Dial = AllottedGeometry.MakeChild(Size, FSlateLayoutTransform(Size * 0.5f));
	FFlingInkPaint Paint(Dial, OutDrawElements, Top, InWidgetStyle.GetColorAndOpacityTint().A);

	Paint.Shape(FFlingInkPaint::Circle(FVector2f::ZeroVector, S->MinimapSize * 0.5f - RimWidth * 0.5f), Ground, Ground, 1.f);
	for (int32 Index = Chart.Roads.Num() - 1; Index >= 0; --Index)
	{
		PaintRoad(Paint, Chart.Roads[Index].Points);
	}
	for (const TArray<FMark>* Group : { &Scenery, &Marks })
	{
		for (const FMark& Mark : *Group)
		{
			PaintMark(Paint, Mark);
		}
	}
	PaintRim(Paint);
	Paint.Picture(Art->GetPicture(TEXT("Helmet")), ToDial(Knight) + FVector2f(0.f, HelmetHeight * 0.5f), HelmetHeight);
	return Paint.GetLayer();
}

void UFlingMinimapWidget::PaintRoad(FFlingInkPaint& Paint, const TArray<FVector2f>& Points) const
{
	const UFlingMapSettings* S = GetDefault<UFlingMapSettings>();
	const UFlingUISettings* UI = GetDefault<UFlingUISettings>();
	const float Radius = S->MinimapSize * 0.5f - RimWidth;
	const float Width = S->MinimapRoadMeters * S->MinimapSize * 0.5f / S->MinimapReachMeters;

	// The stretches of it inside the dial.
	TArray<TArray<FVector2f>> Runs;
	bool bInside = false;
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		FVector2f From = ToDial(Points[Index - 1]);
		FVector2f To = ToDial(Points[Index]);
		const FVector2f End = To;
		if (!ClipToCircle(From, To, Radius))
		{
			bInside = false;
			continue;
		}
		if (!bInside)
		{
			Runs.AddDefaulted_GetRef().Add(From);
		}
		Runs.Last().Add(To);
		bInside = To.Equals(End, UE_KINDA_SMALL_NUMBER);
	}
	for (const TArray<FVector2f>& Run : Runs)
	{
		Paint.Band(Run, Width, S->MainRoadColor, UI->InkColor, RoadInk);
		Paint.Dashes(Run, UI->PaperColor, DashWidth, DashLength, DashGap);
	}
}

void UFlingMinimapWidget::PaintMark(FFlingInkPaint& Paint, const FMark& Mark) const
{
	// Shrinks away at the rim instead of sticking out over it.
	const FVector2f Spot = ToDial(Mark.Spot);
	const float Radius = GetDefault<UFlingMapSettings>()->MinimapSize * 0.5f - RimWidth;
	const float Room = Radius - (Spot - FVector2f(0.f, Mark.Height * 0.5f)).Size();
	const float Scale = FMath::Clamp(Room / (Mark.Height * 0.5f), 0.f, 1.f);
	if (Scale > 0.05f)
	{
		Paint.Picture(GetWorld()->GetSubsystem<UFlingArtSubsystem>()->GetPicture(Mark.Picture), Spot, Mark.Height * Scale);
	}
}

void UFlingMinimapWidget::PaintRim(FFlingInkPaint& Paint) const
{
	const UFlingUISettings* UI = GetDefault<UFlingUISettings>();
	const auto Ring = [&Paint](float Radius, const FLinearColor& Color, float Width)
	{
		TArray<FVector2f> Points = FFlingInkPaint::Circle(FVector2f::ZeroVector, Radius);
		// Goes a step past where it began, so the seam doesn't show.
		const TArray<FVector2f> Start(Points.GetData(), 2);
		Points.Append(Start);
		Paint.Line(Points, Color, Width);
	};
	const float Radius = GetDefault<UFlingMapSettings>()->MinimapSize * 0.5f;
	Ring(Radius - RimWidth * 0.5f, UI->PaperColor, RimWidth);
	Ring(Radius - RimWidth, UI->InkColor, RimInk);
	Ring(Radius, UI->InkColor, RimInk);
}

AFlingGameState* UFlingMinimapWidget::GetFlingState() const
{
	return GetWorld() ? GetWorld()->GetGameState<AFlingGameState>() : nullptr;
}
