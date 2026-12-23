// Easing curves shared by UI tweens and world animations. Pops use BackOut, exits BackIn.
#pragma once

#include "CoreMinimal.h"

enum class EFlingEase : uint8
{
	Linear,
	QuadIn,
	QuadOut,
	BackIn,
	BackOut,
	SineInOut
};

namespace FlingEasing
{
	/** Overshoot of the Back curves (1.70158 is the classic amount). */
	inline constexpr float BackOvershoot = 1.70158f;

	inline float Evaluate(EFlingEase Ease, float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		switch (Ease)
		{
		case EFlingEase::QuadIn:
			return T * T;
		case EFlingEase::QuadOut:
			return 1.f - (1.f - T) * (1.f - T);
		case EFlingEase::BackIn:
			return (BackOvershoot + 1.f) * T * T * T - BackOvershoot * T * T;
		case EFlingEase::BackOut:
		{
			const float U = T - 1.f;
			return 1.f + (BackOvershoot + 1.f) * U * U * U + BackOvershoot * U * U;
		}
		case EFlingEase::SineInOut:
			return -(FMath::Cos(PI * T) - 1.f) * 0.5f;
		default:
			return T;
		}
	}
}
