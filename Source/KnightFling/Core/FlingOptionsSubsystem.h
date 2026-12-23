// What the player chose on the pause screen: music and sounds, on or off. Kept in its own save file, so
// wiping progress leaves it alone. Anything that makes a noise asks here first.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "FlingOptionsSubsystem.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingOptionsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	bool bMusicOn = true;

	UPROPERTY()
	bool bSoundOn = true;
};

UCLASS()
class KNIGHTFLING_API UFlingOptionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UFlingOptionsSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	bool IsMusicOn() const { return Options->bMusicOn; }
	bool IsSoundOn() const { return Options->bSoundOn; }
	void ToggleMusic();
	void ToggleSound();

private:
	void Save() const;

	UPROPERTY(Transient)
	TObjectPtr<UFlingOptionsSave> Options;
};
