// A damped spring around a rest value, for squash-and-stretch. Knock it off rest (squash on impact,
// stretch on dash) and tick it; it wobbles back.
#pragma once

#include "CoreMinimal.h"

struct FFlingSpring
{
	float Value = 1.f;
	float Velocity = 0.f;
	float Rest = 1.f;

	/** Moves the value away from rest at once, e.g. Set(0.7f) for a 30% squash. */
	void Set(float NewValue)
	{
		Value = NewValue;
		Velocity = 0.f;
	}

	void Reset()
	{
		Set(Rest);
	}

	/** Hz: wobbles per second. DampingRatio: 0 wobbles forever, 1 settles without overshoot. */
	void Tick(float DeltaSeconds, float Hz, float DampingRatio)
	{
		// Sub-steps keep the spring stable through long frames.
		const float Omega = 2.f * PI * Hz;
		const int32 Steps = FMath::Clamp(FMath::CeilToInt(DeltaSeconds / (1.f / 120.f)), 1, 8);
		const float Step = DeltaSeconds / Steps;
		for (int32 Index = 0; Index < Steps; ++Index)
		{
			const float Acceleration = -Omega * Omega * (Value - Rest) - 2.f * DampingRatio * Omega * Velocity;
			Velocity += Acceleration * Step;
			Value += Velocity * Step;
		}
	}

	/** Scale for a squash: Value along the squash axis, the other two axes keep the volume. */
	FVector ToSquashScale() const
	{
		const float Axis = FMath::Max(Value, 0.05f);
		const float Side = 1.f / FMath::Sqrt(Axis);
		return FVector(Side, Side, Axis);
	}
};
