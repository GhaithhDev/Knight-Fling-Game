// What a player keeps between sessions: coins, upgrade levels, best distances and the roads they found and picked.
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

	/** On the main road. */
	UPROPERTY()
	float BestDistanceMeters = 0.f;

	/** Best distance on each side road, by Road Id. */
	UPROPERTY()
	TMap<FName, float> SideRoadBests;

	/** Junctions reached at least once: the ones the workshop lets the player pick at. */
	UPROPERTY()
	TSet<FName> UnlockedJunctions;

	/** The road picked at each junction, by their Ids; None = straight on along the junction's own road. A
	 *  junction nobody has picked at yet has no entry. */
	UPROPERTY()
	TMap<FName, FName> RoadPicks;

	/** Side roads whose treasure was reached. */
	UPROPERTY()
	TSet<FName> FoundTreasures;

	UPROPERTY()
	int32 RunsCompleted = 0;

	UPROPERTY()
	bool bReachedDemoEnd = false;
};
