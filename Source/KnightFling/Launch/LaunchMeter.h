// The power meter's motion: it sweeps from empty to full and back at a steady rate until released.
#pragma once

#include "CoreMinimal.h"

struct FLaunchMeter
{
	void Start()
	{
		Phase = 0.f;
	}

	void Tick(float DeltaSeconds, float CyclesPerSecond)
	{
		Phase = FMath::Fmod(Phase + DeltaSeconds * CyclesPerSecond, 1.f);
	}

	/** 0 (empty) to 1 (full): a triangle wave starting empty. */
	float GetValue() const
	{
		return 1.f - FMath::Abs(1.f - 2.f * Phase);
	}

private:
	float Phase = 0.f;
};
