// Draws the UI's hand-inked shapes straight onto the screen: flat fills with an ink line round them. For
// pictures that boxes and text can't make (the road arrows, the seal, the padlock, the helmet). Used from a
// widget's NativePaint; positions are in the widget's own pixels.
#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/RenderingCommon.h"

class FSlateWindowElementList;

class FFlingInkPaint
{
public:
	/** Each shape goes on top of the ones before it, from Layer up. */
	FFlingInkPaint(const FGeometry& InGeometry, FSlateWindowElementList& InElements, int32 InLayer, float InOpacity);

	/** A filled outline. The points must go round a shape with no dents in it. */
	void Shape(const TArray<FVector2f>& Points, const FLinearColor& Fill, const FLinearColor& Ink, float InkWidth);

	/** A band of even width along Middle, inked along both sides and across its start, open at its end. */
	void Band(const TArray<FVector2f>& Middle, float Width, const FLinearColor& Fill, const FLinearColor& Ink, float InkWidth);

	void Line(const TArray<FVector2f>& Points, const FLinearColor& Color, float Width);

	/** Points round a circle, for Shape. Waves gives it that many bumps round its rim, WaveDepth pixels deep. */
	static TArray<FVector2f> Circle(const FVector2f& Center, float Radius, int32 Waves = 0, float WaveDepth = 0.f);

	/** Points along a curve that leaves From along FromTangent and arrives at To along ToTangent. */
	static TArray<FVector2f> Curve(const FVector2f& From, const FVector2f& FromTangent, const FVector2f& To, const FVector2f& ToTangent, int32 Steps);

	int32 GetLayer() const { return Layer; }

private:
	void Fill(const TArray<FVector2f>& Points, const TArray<SlateIndex>& Triangles, const FLinearColor& Color);
	FLinearColor Faded(const FLinearColor& Color) const { return Color.CopyWithNewOpacity(Color.A * Opacity); }

	const FGeometry& Geometry;
	FSlateWindowElementList& Elements;
	int32 Layer;
	float Opacity;
};
