// Colours written the way the art guide prints them (#RRGGBB), converted to the linear values Unreal uses.
#pragma once

#include "CoreMinimal.h"

namespace FlingColor
{
	inline FLinearColor Hex(const TCHAR* Code, float Alpha = 1.f)
	{
		FLinearColor Color = FLinearColor::FromSRGBColor(FColor::FromHex(Code));
		Color.A = Alpha;
		return Color;
	}
}
