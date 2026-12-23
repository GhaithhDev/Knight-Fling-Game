#include "Core/FlingOptionsSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "KnightFling.h"

namespace
{
	const TCHAR* const OptionsSlot = TEXT("KnightFlingOptions");
	constexpr int32 OptionsUser = 0;
}

UFlingOptionsSubsystem* UFlingOptionsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UFlingOptionsSubsystem>() : nullptr;
}

void UFlingOptionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UGameplayStatics::DoesSaveGameExist(OptionsSlot, OptionsUser))
	{
		Options = Cast<UFlingOptionsSave>(UGameplayStatics::LoadGameFromSlot(OptionsSlot, OptionsUser));
	}
	if (!Options)
	{
		Options = NewObject<UFlingOptionsSave>(this);
	}
}

void UFlingOptionsSubsystem::ToggleMusic()
{
	Options->bMusicOn = !Options->bMusicOn;
	Save();
}

void UFlingOptionsSubsystem::ToggleSound()
{
	Options->bSoundOn = !Options->bSoundOn;
	Save();
}

void UFlingOptionsSubsystem::Save() const
{
	if (!UGameplayStatics::SaveGameToSlot(Options, OptionsSlot, OptionsUser))
	{
		UE_LOG(LogFling, Warning, TEXT("Could not save the options."));
	}
}
