// Controls: the keys for each action. The player controller builds its Enhanced Input actions and
// mapping from these at startup. Project Settings > Knight Fling > Controls.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingInputSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Controls"))
class KNIGHTFLING_API UFlingInputSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingInputSettings();

	/** Wind up, release, dash, skip and continue. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> PrimaryKeys;

	/** Shield slam while flying. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> SlamKeys;

	/** Tilt the aim up. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> AimUpKeys;

	/** Tilt the aim down. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> AimDownKeys;

	/** Analog axes that tilt the aim (stick up = aim up). */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> AimAxisKeys;

	/** Steer left and right while flying, and the analog axes that do the same. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> SteerRightKeys;

	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> SteerLeftKeys;

	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> SteerAxisKeys;

	/** Music off and on. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> MusicKeys;

	/** Pause and resume. Escape stops play in the editor, so P is there too. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> PauseKeys;

	/** Open and close the map. */
	UPROPERTY(Config, EditAnywhere, Category = "Keys")
	TArray<FKey> MapKeys;
};
