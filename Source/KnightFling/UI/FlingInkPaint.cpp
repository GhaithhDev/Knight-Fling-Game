#include "UI/FlingInkPaint.h"

#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr int32 CirclePoints = 48;
}

FFlingInkPaint::FFlingInkPaint(const FGeometry& InGeometry, FSlateWindowElementList& InElements, int32 InLayer, float InOpacity)
	: Geometry(InGeometry)
	, Elements(InElements)
	, Layer(InLayer)
	, Opacity(InOpacity)
{
}

void FFlingInkPaint::Fill(const TArray<FVector2f>& Points, const TArray<SlateIndex>& Triangles, const FLinearColor& Color)
{
	const FSlateRenderTransform& ToScreen = Geometry.ToPaintGeometry().GetAccumulatedRenderTransform();
	const FColor Tint = Faded(Color).ToFColor(true);
	TArray<FSlateVertex> Vertices;
	Vertices.Reserve(Points.Num());
	for (const FVector2f& Point : Points)
	{
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(ToScreen, Point, FVector2f::ZeroVector, Tint));
	}
	const FSlateResourceHandle White = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
	FSlateDrawElement::MakeCustomVerts(Elements, ++Layer, White, Vertices, Triangles, nullptr, 0, 0);
}

void FFlingInkPaint::Line(const TArray<FVector2f>& Points, const FLinearColor& Color, float Width)
{
	FSlateDrawElement::MakeLines(Elements, ++Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Faded(Color), true, Width);
}

void FFlingInkPaint::Shape(const TArray<FVector2f>& Points, const FLinearColor& Color, const FLinearColor& Ink, float InkWidth)
{
	TArray<SlateIndex> Triangles;
	for (int32 Index = 2; Index < Points.Num(); ++Index)
	{
		Triangles.Append({ 0, static_cast<SlateIndex>(Index - 1), static_cast<SlateIndex>(Index) });
	}
	Fill(Points, Triangles, Color);

	TArray<FVector2f> Rim = Points;
	Rim.Add(Points[0]);
	Line(Rim, Ink, InkWidth);
}

void FFlingInkPaint::Band(const TArray<FVector2f>& Middle, float Width, const FLinearColor& Color, const FLinearColor& Ink, float InkWidth)
{
	TArray<FVector2f> Points;
	TArray<FVector2f> Left;
	TArray<FVector2f> Right;
	TArray<SlateIndex> Triangles;
	for (int32 Index = 0; Index < Middle.Num(); ++Index)
	{
		const FVector2f Along = (Middle[FMath::Min(Index + 1, Middle.Num() - 1)] - Middle[FMath::Max(Index - 1, 0)]).GetSafeNormal();
		const FVector2f Side = FVector2f(-Along.Y, Along.X) * Width * 0.5f;
		Left.Add(Middle[Index] - Side);
		Right.Add(Middle[Index] + Side);
		Points.Add(Left.Last());
		Points.Add(Right.Last());
		if (Index > 0)
		{
			const SlateIndex Base = Index * 2;
			Triangles.Append({ static_cast<SlateIndex>(Base - 2), static_cast<SlateIndex>(Base - 1), Base, Base, static_cast<SlateIndex>(Base - 1), static_cast<SlateIndex>(Base + 1) });
		}
	}
	Fill(Points, Triangles, Color);
	Line(Left, Ink, InkWidth);
	Line(Right, Ink, InkWidth);
	Line({ Left[0], Right[0] }, Ink, InkWidth);
}

TArray<FVector2f> FFlingInkPaint::Circle(const FVector2f& Center, float Radius, int32 Waves, float WaveDepth)
{
	TArray<FVector2f> Points;
	for (int32 Index = 0; Index < CirclePoints; ++Index)
	{
		const float Angle = 2.f * PI * Index / CirclePoints;
		const float Reach = Radius + WaveDepth * FMath::Cos(Angle * Waves);
		Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Reach);
	}
	return Points;
}

TArray<FVector2f> FFlingInkPaint::Curve(const FVector2f& From, const FVector2f& FromTangent, const FVector2f& To, const FVector2f& ToTangent, int32 Steps)
{
	TArray<FVector2f> Points;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		Points.Add(FMath::CubicInterp(From, FromTangent, To, ToTangent, static_cast<float>(Step) / Steps));
	}
	return Points;
}
