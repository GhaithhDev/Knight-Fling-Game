// Plays feel presets by name: hit-stop freezes, slow motion, camera trauma (shake), FOV kicks,
// pulses and sounds, all on the same frame. Gameplay calls Play("GuardHit", Location); the camera rig reads
// GetShakeAmount() and GetFovKick() each frame. Time is measured in real seconds, so a freeze ends on
// time even though it stops game time. Reads Project Settings > Knight Fling > Feel.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingFeelSettings.h"
#include "Subsystems/WorldSubsystem.h"

#include "FlingFeelSubsystem.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingFeelSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UFlingFeelSubsystem* Get(const UObject* WorldContext);

	/**
	 * Plays the preset. Intensity scales its shake and FOV kick (an impact's strength). Its pulse, if it
	 * has one, stays at Location or travels with Follow.
	 */
	void Play(FName PresetName, const FVector& Location, float Intensity = 1.f, AActor* Follow = nullptr);

	/** Clears freezes, slow motion and shake (between runs). */
	void ResetFeel();

	/** Shake strength, 0 to 1 (trauma squared). */
	float GetShakeAmount() const { return Trauma * Trauma; }

	float GetFovKick() const { return FovKick; }

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void ApplyTimeDilation(float Dilation);
	void PlaySound(FName PresetName, const FFeelPreset& Preset, const FVector& Location, float Intensity);
	int32 CountStreak(FName PresetName, const FFeelPreset& Preset);

	struct FStreak
	{
		int32 Count = 0;
		double LastTime = 0.0;
	};
	/** Repeats of each preset in quick succession. */
	TMap<FName, FStreak> Streaks;

	double FreezeUntil = 0.0;
	double SlowMoUntil = 0.0;
	float SlowMoScale = 1.f;
	float AppliedDilation = 1.f;
	float Trauma = 0.f;
	float FovKick = 0.f;
};
