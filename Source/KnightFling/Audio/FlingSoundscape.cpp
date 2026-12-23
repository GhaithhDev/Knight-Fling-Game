#include "Audio/FlingSoundscape.h"

#include "Components/AudioComponent.h"
#include "Core/FlingGameState.h"
#include "Core/FlingOptionsSubsystem.h"
#include "Engine/World.h"
#include "Settings/FlingAudioSettings.h"
#include "Sound/SoundBase.h"

namespace
{
	/** A loop at exactly 0 may be stopped by the engine, which would put the two music layers out of step. */
	constexpr float InaudibleVolume = 0.0005f;
}

AFlingSoundscape::AFlingSoundscape()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	TunePlayer = CreateLoop(TEXT("Tune"));
	DrumsPlayer = CreateLoop(TEXT("Drums"));
	WindPlayer = CreateLoop(TEXT("Wind"));
}

UAudioComponent* AFlingSoundscape::CreateLoop(const TCHAR* Name)
{
	UAudioComponent* Player = CreateDefaultSubobject<UAudioComponent>(Name);
	Player->SetupAttachment(GetRootComponent());
	Player->bAutoActivate = false;
	Player->bAllowSpatialization = false;
	return Player;
}

void AFlingSoundscape::BeginPlay()
{
	Super::BeginPlay();
	const UFlingAudioSettings* Settings = GetDefault<UFlingAudioSettings>();
	StartLoop(Tune, TunePlayer, Settings->MusicTune);
	StartLoop(Drums, DrumsPlayer, Settings->MusicDrums);
	StartLoop(Wind, WindPlayer, Settings->WindLoop);
}

void AFlingSoundscape::StartLoop(FLayer& Layer, UAudioComponent* Player, const TSoftObjectPtr<USoundBase>& Sound)
{
	Layer.Player = Player;
	Player->SetSound(Sound.LoadSynchronous());
	Player->SetVolumeMultiplier(InaudibleVolume);
	Player->Play();
}

void AFlingSoundscape::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UFlingAudioSettings* Settings = GetDefault<UFlingAudioSettings>();
	const AFlingGameState* State = GetWorld()->GetGameState<AFlingGameState>();
	const bool bFlying = State && State->GetPhase() == EFlingPhase::Flying;

	const UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this);
	const bool bMusicOn = !Options || Options->IsMusicOn();
	const bool bSoundOn = !Options || Options->IsSoundOn();

	const float Music = bMusicOn ? Settings->MusicVolume : 0.f;
	Ease(Tune, Music * (bFlying ? 1.f : Settings->CalmShare), DeltaSeconds);
	Ease(Drums, bFlying ? Music : 0.f, DeltaSeconds);

	const float Speed = bFlying && bSoundOn && WindSource.IsValid() ? WindSource->GetVelocity().Size() : 0.f;
	const float Rush = FMath::GetMappedRangeValueClamped(Settings->WindSpeed, FVector2D(0.f, 1.f), Speed);
	Ease(Wind, Rush * Settings->WindVolume * Settings->EffectsVolume, DeltaSeconds);
	WindPlayer->SetPitchMultiplier(FMath::Lerp(Settings->WindPitch.X, Settings->WindPitch.Y, Rush));
}

void AFlingSoundscape::Ease(FLayer& Layer, float Target, float DeltaSeconds)
{
	const float FadeSeconds = FMath::Max(GetDefault<UFlingAudioSettings>()->FadeSeconds, 0.01f);
	Layer.Volume = FMath::FInterpConstantTo(Layer.Volume, Target, DeltaSeconds, 1.f / FadeSeconds);
	Layer.Player->SetVolumeMultiplier(FMath::Max(Layer.Volume, InaudibleVolume));
}
