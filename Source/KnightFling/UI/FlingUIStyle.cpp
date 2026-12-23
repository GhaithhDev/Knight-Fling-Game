#include "UI/FlingUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Settings/FlingUISettings.h"
#include "Styling/CoreStyle.h"

namespace
{
	FLinearColor Tinted(const FLinearColor& Color, float Amount)
	{
		return FLinearColor(Color.R * Amount, Color.G * Amount, Color.B * Amount, Color.A);
	}

	bool IsHeading(EFlingText Kind)
	{
		return Kind == EFlingText::Heading || Kind == EFlingText::SceneHeading;
	}

	bool IsOverScene(EFlingText Kind)
	{
		return Kind == EFlingText::SceneBody || Kind == EFlingText::SceneHeading;
	}

	const FMargin ButtonPadding(30.f, 11.f);

	/** How far the label drops while a button is held down, in pixels, so the press reads physically. */
	constexpr float PressDrop = 2.f;

	/** Side of a square whose diagonal is 1: a diamond is this square on its corner. */
	constexpr float DiamondSide = 0.7071f;
}

FSlateFontInfo FlingUIStyle::Font(EFlingText Kind, int32 Size)
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	const TSoftObjectPtr<UObject>& Chosen = IsHeading(Kind) ? Settings->HeadingFont : Settings->BodyFont;
	UObject* Family = Chosen.LoadSynchronous();
	FSlateFontInfo FontInfo = Family
		? FSlateFontInfo(Family, Size, Settings->FontTypeface)
		: FCoreStyle::GetDefaultFontStyle(Settings->FontTypeface, Size);
	if (IsOverScene(Kind))
	{
		FontInfo.OutlineSettings.OutlineSize = Settings->SceneTextOutline;
		FontInfo.OutlineSettings.OutlineColor = Settings->PaperColor;
	}
	return FontInfo;
}

FSlateBrush FlingUIStyle::BoxBrush(const FLinearColor& Fill, const FLinearColor& Outline, float Radius, float OutlineWidth)
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	const float R = Radius >= 0.f ? Radius : Settings->CornerRadius;

	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
	Brush.TintColor = FSlateColor(Fill);
	Brush.OutlineSettings.CornerRadii = FVector4(R, R, R, R);
	Brush.OutlineSettings.Color = FSlateColor(Outline);
	Brush.OutlineSettings.Width = OutlineWidth >= 0.f ? OutlineWidth : Settings->OutlineWidth;
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	return Brush;
}

UTextBlock* FlingUIStyle::MakeText(UWidgetTree& Tree, EFlingText Kind, const FText& Text, int32 Size, const FLinearColor& Color)
{
	UTextBlock* Block = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	Block->SetFont(Font(Kind, Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetJustification(ETextJustify::Center);
	Block->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return Block;
}

UBorder* FlingUIStyle::MakePanel(UWidgetTree& Tree, const FLinearColor& Fill, const FMargin& Padding)
{
	UBorder* Panel = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(BoxBrush(Fill, GetDefault<UFlingUISettings>()->InkColor));
	Panel->SetPadding(Padding);
	Panel->SetHorizontalAlignment(HAlign_Fill);
	Panel->SetVerticalAlignment(VAlign_Fill);
	Panel->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return Panel;
}

UImage* FlingUIStyle::MakeBox(UWidgetTree& Tree, const FLinearColor& Fill, float OutlineWidth)
{
	UImage* Box = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	Box->SetBrush(BoxBrush(Fill, GetDefault<UFlingUISettings>()->InkColor, 0.f, OutlineWidth));
	Box->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	return Box;
}

UWidget* FlingUIStyle::MakeDiamond(UWidgetTree& Tree, bool bFilled, float Size)
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	USizeBox* Frame = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Frame->SetWidthOverride(Size * DiamondSide);
	Frame->SetHeightOverride(Size * DiamondSide);

	UImage* Square = MakeBox(Tree, bFilled ? Settings->AccentColor : Settings->PaperColor.CopyWithNewOpacity(0.55f), Settings->OutlineWidth);
	Square->SetRenderTransformAngle(45.f);
	Frame->AddChild(Square);
	return Frame;
}

UButton* FlingUIStyle::MakeButton(UWidgetTree& Tree, const FText& Label, int32 FontSize, UTextBlock** OutLabel)
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	UButton* Button = Tree.ConstructWidget<UButton>(UButton::StaticClass());
	SetButtonColor(*Button, Settings->AccentColor, ButtonPadding);
	Button->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	UTextBlock* Text = MakeText(Tree, EFlingText::Heading, Label, FontSize, Settings->PaperColor);
	Button->SetContent(Text);
	if (OutLabel)
	{
		*OutLabel = Text;
	}
	return Button;
}

void FlingUIStyle::SetButtonColor(UButton& Button, const FLinearColor& Color, const FMargin& Padding)
{
	const UFlingUISettings* Settings = GetDefault<UFlingUISettings>();
	FButtonStyle Style;
	Style.SetNormal(BoxBrush(Color, Settings->InkColor));
	Style.SetHovered(BoxBrush(Tinted(Color, 1.35f), Settings->InkColor));
	Style.SetPressed(BoxBrush(Tinted(Color, 0.75f), Settings->InkColor));
	Style.SetDisabled(BoxBrush(Settings->DisabledButtonColor, Settings->InkColor));
	Style.SetNormalPadding(Padding);
	Style.SetPressedPadding(FMargin(Padding.Left, Padding.Top + PressDrop, Padding.Right, Padding.Bottom - PressDrop));
	Button.SetStyle(Style);
}

UCanvasPanelSlot* FlingUIStyle::Place(UCanvasPanel& Canvas, UWidget& Child, const FVector2D& Anchor, const FVector2D& Alignment, const FVector2D& Offset)
{
	UCanvasPanelSlot* Slot = Canvas.AddChildToCanvas(&Child);
	Slot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
	Slot->SetAlignment(Alignment);
	Slot->SetPosition(Offset);
	Slot->SetAutoSize(true);
	return Slot;
}

UCanvasPanelSlot* FlingUIStyle::Stretch(UCanvasPanel& Canvas, UWidget& Child, const FAnchors& Anchors, const FMargin& Offsets)
{
	UCanvasPanelSlot* Slot = Canvas.AddChildToCanvas(&Child);
	Slot->SetAnchors(Anchors);
	Slot->SetOffsets(Offsets);
	return Slot;
}
