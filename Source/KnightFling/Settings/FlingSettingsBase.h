// Base for every Knight Fling settings page. Each subclass holds one system's tunables and shows up under
// Project Settings > Knight Fling. Values save to Config/DefaultGame.ini, so tuning changes diff in git.
// Defaults live in each subclass's constructor; read them anywhere with GetDefault<UFlingXSettings>().
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "FlingSettingsBase.generated.h"

UCLASS(Abstract, Config = Game, DefaultConfig)
class KNIGHTFLING_API UFlingSettingsBase : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Knight Fling"); }
};
