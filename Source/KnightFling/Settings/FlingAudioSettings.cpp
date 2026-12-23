#include "Settings/FlingAudioSettings.h"

#include "Sound/SoundBase.h"

namespace
{
	TSoftObjectPtr<USoundBase> Sound(const TCHAR* Name)
	{
		return TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/Audio/%s.%s"), Name, Name)));
	}
}

UFlingAudioSettings::UFlingAudioSettings()
{
	MusicTune = Sound(TEXT("L_Tune"));
	MusicDrums = Sound(TEXT("L_Drums"));
	WindLoop = Sound(TEXT("L_Wind"));
}
