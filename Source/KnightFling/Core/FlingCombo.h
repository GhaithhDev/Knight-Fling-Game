// Counts hits in quick succession. The game mode feeds it hits, coins and time; it holds the count until
// the window runs out. Reads Project Settings > Knight Fling > Combo.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingComboSettings.h"

struct FFlingCombo
{
	void AddHit()
	{
		++Count;
		SecondsLeft = GetDefault<UFlingComboSettings>()->WindowSeconds;
	}

	/** Coins keep a running combo alive a little longer. */
	void AddCoin()
	{
		const UFlingComboSettings* Settings = GetDefault<UFlingComboSettings>();
		SecondsLeft = Count > 0 ? FMath::Min(SecondsLeft + Settings->CoinSeconds, Settings->WindowSeconds) : 0.f;
	}

	void Tick(float DeltaSeconds)
	{
		SecondsLeft = FMath::Max(SecondsLeft - DeltaSeconds, 0.f);
		if (SecondsLeft <= 0.f)
		{
			Count = 0;
		}
	}

	int32 GetCount() const { return Count; }
	int32 GetMultiplier() const { return GetDefault<UFlingComboSettings>()->GetMultiplier(Count); }

	/** Share of the window left, 1 to 0. */
	float GetTimeShare() const { return SecondsLeft / FMath::Max(GetDefault<UFlingComboSettings>()->WindowSeconds, 0.01f); }

private:
	int32 Count = 0;
	float SecondsLeft = 0.f;
};
