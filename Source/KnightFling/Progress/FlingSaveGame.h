// What a player keeps between sessions: coins, upgrade levels and best distance.
// Only the progress subsystem reads or writes it.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"

#include "FlingSaveGame.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Coins = 0;

	/** Upgrade Id to level bought. */
	UPROPERTY()
	TMap<FName, int32> UpgradeLevels;

	UPROPERTY()
	float BestDistanceMeters = 0.f;

	UPROPERTY()
	int32 RunsCompleted = 0;

	UPROPERTY()
	bool bReachedDemoEnd = false;
};
