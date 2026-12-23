// How the ink post-process (PP_Ink) outlines a model. Written to the custom depth stencil, so the values
// must match the stencil checks in SourceArt/unreal/import_art.py.
#pragma once

#include "CoreMinimal.h"

#include "FlingInk.generated.h"

UENUM(BlueprintType)
enum class EFlingInk : uint8
{
	/** Standard thin outline. */
	Scenery = 0,
	/** Thicker outline: the knight. */
	Hero = 1,
	/** Things the knight can hit. */
	Interactive = 2,
	/** No outline (speed lines, flashes). */
	None = 255
};
