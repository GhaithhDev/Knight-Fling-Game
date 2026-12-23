// The house UI look in one place, after page 8 of the art guide: ink on paper, thin ink outlines, small
// corners, plume-red buttons, a serif for headings and a plain sans for everything else. Text drawn
// straight over the game gets a paper edge so it reads on any background. Widgets build their layouts
// with these helpers so every screen matches. Reads Project Settings > Knight Fling > UI.
#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "Widgets/Layout/Anchors.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UTextBlock;
class UWidget;
class UWidgetTree;

/** What a piece of text is for; picks its font and edge. */
enum class EFlingText : uint8
{
	/** Sans, on a panel. */
	Body,
	/** Serif, on a panel. */
	Heading,
	/** Sans over the game, with a paper edge. */
	SceneBody,
	/** Serif over the game, with a paper edge. */
	SceneHeading
};

namespace FlingUIStyle
{
	FSlateFontInfo Font(EFlingText Kind, int32 Size);

	/** A filled rectangle with an outline. Radius and width below 0 use the house values. */
	FSlateBrush BoxBrush(const FLinearColor& Fill, const FLinearColor& Outline, float Radius = -1.f, float OutlineWidth = -1.f);

	UTextBlock* MakeText(UWidgetTree& Tree, EFlingText Kind, const FText& Text, int32 Size, const FLinearColor& Color);

	/** A panel with an ink outline; add one child with SetContent. */
	UBorder* MakePanel(UWidgetTree& Tree, const FLinearColor& Fill, const FMargin& Padding);

	/** A plain box image (gauge parts, rules). */
	UImage* MakeBox(UWidgetTree& Tree, const FLinearColor& Fill, float OutlineWidth = 0.f);

	/** One ability charge: a filled red diamond, or an empty ink outline once used. */
	UWidget* MakeDiamond(UWidgetTree& Tree, bool bFilled, float Size);

	/** A button with a label. OutLabel receives the label so callers can change its text. */
	UButton* MakeButton(UWidgetTree& Tree, const FText& Label, int32 FontSize, UTextBlock** OutLabel = nullptr);

	/** Fills a button's states from one colour: hovered is lighter, pressed darker. */
	void SetButtonColor(UButton& Button, const FLinearColor& Color, const FMargin& Padding);

	/** Adds Child to Canvas at an anchor point, sized to its content. */
	UCanvasPanelSlot* Place(UCanvasPanel& Canvas, UWidget& Child, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset = FVector2D::ZeroVector);

	/** Adds Child to Canvas stretched over the given anchors. */
	UCanvasPanelSlot* Stretch(UCanvasPanel& Canvas, UWidget& Child, const FAnchors& Anchors, const FMargin& Offsets = FMargin(0.f));
}
