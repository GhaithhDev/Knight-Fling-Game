#include "Feel/FlingFeelSubsystem.h"

#include "Core/FlingOptionsSubsystem.h"
#include "Engine/World.h"
#include "Feel/FlingPulse.h"
#include "Kismet/GameplayStatics.h"
#include "KnightFling.h"
#include "Misc/App.h"
#include "Settings/FlingAudioSettings.h"
#include "Settings/FlingFeelSettings.h"
#include "Sound/SoundBase.h"

UFlingFeelSubsystem* UFlingFeelSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UFlingFeelSubsystem>() : nullptr;
}

void UFlingFeelSubsystem::Play(FName PresetName, const FVector& Location, float Intensity, AActor* Follow)
{
	if (PresetName.IsNone())
	{
		return;
	}
	const FFeelPreset* Preset = GetDefault<UFlingFeelSettings>()->Presets.Find(PresetName);
	if (!Preset)
	{
		UE_LOG(LogFling, Warning, TEXT("Feel preset '%s' is not in the feel settings."), *PresetName.ToString());
		return;
	}

	const double Now = FPlatformTime::Seconds();
	if (Preset->FreezeSeconds > 0.f)
	{
		FreezeUntil = FMath::Max(FreezeUntil, Now + Preset->FreezeSeconds);
	}
	if (Preset->SlowMoSeconds > 0.f)
	{
		SlowMoUntil = FMath::Max(SlowMoUntil, Now + Preset->SlowMoSeconds);
		SlowMoScale = Preset->SlowMoScale;
	}

	Trauma = FMath::Min(1.f, Trauma + Preset->Trauma * Intensity);

	// The strongest kick wins rather than adding up, so a burst of hits doesn't fling the FOV.
	const float Kick = Preset->FovKickDegrees * Intensity;
	if (FMath::Abs(Kick) > FMath::Abs(FovKick))
	{
		FovKick = Kick;
	}

	AFlingPulse::Spawn(GetWorld(), Preset->Pulse, Location, Follow);

	PlaySound(PresetName, *Preset, Location, Intensity);
}

void UFlingFeelSubsystem::PlaySound(FName PresetName, const FFeelPreset& Preset, const FVector& Location, float Intensity)
{
	const UFlingOptionsSubsystem* Options = UFlingOptionsSubsystem::Get(this);
	USoundBase* Sound = Preset.Sound.LoadSynchronous();
	if (!Sound || (Options && !Options->IsSoundOn()))
	{
		return;
	}
	const float Semitones = CountStreak(PresetName, Preset) * Preset.StreakSemitones + Intensity * Preset.IntensitySemitones;
	const float Pitch = FMath::FRandRange(Preset.PitchRange.X, Preset.PitchRange.Y) * FMath::Pow(2.f, Semitones / 12.f);
	// Everything happens just ahead of the camera, so sounds play flat rather than placed in the world.
	UGameplayStatics::PlaySound2D(this, Sound, Preset.Volume * GetDefault<UFlingAudioSettings>()->EffectsVolume, Pitch);
}

int32 UFlingFeelSubsystem::CountStreak(FName PresetName, const FFeelPreset& Preset)
{
	FStreak& Streak = Streaks.FindOrAdd(PresetName);
	const double Now = FPlatformTime::Seconds();
	Streak.Count = Now - Streak.LastTime <= Preset.StreakSeconds ? FMath::Min(Streak.Count + 1, Preset.StreakMax) : 0;
	Streak.LastTime = Now;
	return Streak.Count;
}

void UFlingFeelSubsystem::ResetFeel()
{
	FreezeUntil = 0.0;
	SlowMoUntil = 0.0;
	Trauma = 0.f;
	FovKick = 0.f;
	ApplyTimeDilation(1.f);
}

void UFlingFeelSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UFlingFeelSettings* Settings = GetDefault<UFlingFeelSettings>();
	const double Now = FPlatformTime::Seconds();
	const float RealDelta = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.1f);

	float Dilation = 1.f;
	if (Now < FreezeUntil)
	{
		Dilation = Settings->FreezeTimeDilation;
	}
	else if (Now < SlowMoUntil)
	{
		Dilation = SlowMoScale;
	}
	ApplyTimeDilation(Dilation);

	Trauma = FMath::Max(0.f, Trauma - Settings->TraumaDecayPerSecond * RealDelta);
	FovKick = FMath::FInterpTo(FovKick, 0.f, RealDelta, Settings->FovKickRecoverSharpness);
}

TStatId UFlingFeelSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UFlingFeelSubsystem, STATGROUP_Tickables);
}

void UFlingFeelSubsystem::Deinitialize()
{
	ApplyTimeDilation(1.f);
	Super::Deinitialize();
}

bool UFlingFeelSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UFlingFeelSubsystem::ApplyTimeDilation(float Dilation)
{
	// Only this subsystem changes time dilation, so it only writes when the value moves.
	if (FMath::IsNearlyEqual(Dilation, AppliedDilation))
	{
		return;
	}
	AppliedDilation = Dilation;
	UGameplayStatics::SetGlobalTimeDilation(this, Dilation);
}
