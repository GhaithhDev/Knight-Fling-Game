#include "Settings/FlingFeelSettings.h"

#include "Sound/SoundBase.h"

namespace
{
	FFeelPreset Preset(float Freeze, float Trauma, float Fov, float SlowScale = 1.f, float SlowSeconds = 0.f)
	{
		FFeelPreset Result;
		Result.FreezeSeconds = Freeze;
		Result.Trauma = Trauma;
		Result.FovKickDegrees = Fov;
		Result.SlowMoScale = SlowScale;
		Result.SlowMoSeconds = SlowSeconds;
		return Result;
	}

	FBurstStyle Burst(const TCHAR* Model, int32 Count, float Speed, float UpBias, float SideBias, float Size, float Lifetime)
	{
		FBurstStyle Result;
		Result.Model = Model;
		Result.Count = Count;
		Result.Speed = Speed;
		Result.UpBias = UpBias;
		Result.SideBias = SideBias;
		Result.Size = Size;
		Result.Lifetime = Lifetime;
		return Result;
	}

	FPulseStyle Pulse(const TCHAR* Model, const FVector& StartScale, const FVector& EndScale, float Seconds,
		const FVector& Offset = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		FPulseStyle Result;
		Result.Model = Model;
		Result.StartScale = StartScale;
		Result.EndScale = EndScale;
		Result.Seconds = Seconds;
		Result.Offset = Offset;
		Result.Rotation = Rotation;
		return Result;
	}
}

UFlingFeelSettings::UFlingFeelSettings()
{
	// Feedback scales with how well the player did: a weak launch barely shakes, PERFECT freezes,
	// kicks the FOV and slows time for a beat.
	Presets.Add(TEXT("ChargeRelease"), Preset(0.f, 0.12f, 2.f));
	Presets.Add(TEXT("LaunchWeak"), Preset(0.f, 0.15f, 3.f));
	Presets.Add(TEXT("LaunchGood"), Preset(0.04f, 0.3f, 6.f));
	Presets.Add(TEXT("LaunchGreat"), Preset(0.06f, 0.42f, 8.f));
	Presets.Add(TEXT("LaunchPerfect"), Preset(0.09f, 0.6f, 12.f, 0.4f, 0.25f));

	Presets.Add(TEXT("GuardHit"), Preset(0.05f, 0.35f, 4.f));
	Presets.Add(TEXT("CrateHit"), Preset(0.03f, 0.25f, 3.f));
	Presets.Add(TEXT("CoinPickup"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("HaystackBounce"), Preset(0.04f, 0.3f, 6.f));
	Presets.Add(TEXT("SpikeHit"), Preset(0.08f, 0.6f, -4.f));

	Presets.Add(TEXT("GroundImpactSmall"), Preset(0.f, 0.15f, 0.f));
	Presets.Add(TEXT("GroundImpactBig"), Preset(0.03f, 0.45f, 3.f));
	Presets.Add(TEXT("Dash"), Preset(0.f, 0.2f, 10.f));
	Presets.Add(TEXT("Slam"), Preset(0.f, 0.2f, -6.f));
	Presets.Add(TEXT("SlamImpact"), Preset(0.06f, 0.6f, 6.f));

	Presets.Add(TEXT("DemoEnd"), Preset(0.15f, 0.8f, 10.f, 0.25f, 1.2f));
	Presets.Add(TEXT("UpgradeBought"), Preset(0.f, 0.f, 0.f));

	Presets.Add(TEXT("Smash"), Preset(0.05f, 0.3f, 8.f));
	Presets.Add(TEXT("ShieldPickup"), Preset(0.f, 0.f, 4.f));
	Presets.Add(TEXT("MudSplat"), Preset(0.03f, 0.25f, -5.f));
	Presets.Add(TEXT("ComboUp"), Preset(0.f, 0.f, 3.f));
	Presets.Add(TEXT("ComboPeak"), Preset(0.04f, 0.2f, 8.f, 0.5f, 0.3f));
	Presets.Add(TEXT("BestPassed"), Preset(0.f, 0.1f, 7.f, 0.45f, 0.35f));
	Presets.Add(TEXT("ChargeTick"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("AimTick"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("TallyTick"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("TallyDone"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("NewBest"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("CannotAfford"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("ButtonPress"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("JunctionFound"), Preset(0.f, 0.1f, 7.f, 0.45f, 0.35f));
	Presets.Add(TEXT("RoadPicked"), Preset(0.f, 0.f, 0.f));
	Presets.Add(TEXT("Treasure"), Preset(0.1f, 0.6f, 10.f, 0.3f, 0.8f));
	AddSounds();

	Presets[TEXT("Smash")].Pulse = TEXT("SmashFlash");
	Presets[TEXT("Dash")].Pulse = TEXT("SwordStroke");
	Presets[TEXT("SlamImpact")].Pulse = TEXT("DustRing");
	Presets[TEXT("GroundImpactBig")].Pulse = TEXT("SmallDustRing");

	Bursts.Add(TEXT("Dust"), Burst(TEXT("Puff"), 9, 420.f, 0.8f, 0.5f, 34.f, 0.7f));
	Bursts.Add(TEXT("Mud"), Burst(TEXT("MudBlob"), 12, 620.f, 0.9f, 0.7f, 26.f, 0.8f));
	Bursts.Add(TEXT("Splinters"), Burst(TEXT("Splinter"), 14, 900.f, 0.6f, 0.9f, 46.f, 1.2f));
	Bursts.Add(TEXT("Planks"), Burst(TEXT("Splinter"), 12, 1000.f, 0.6f, 1.2f, 95.f, 1.3f));
	Bursts.Add(TEXT("Wood"), Burst(TEXT("Splinter"), 9, 700.f, 0.7f, 0.6f, 34.f, 1.f));
	Bursts.Add(TEXT("Sparkle"), Burst(TEXT("Spark"), 7, 520.f, 0.7f, 0.6f, 26.f, 0.45f));
	Bursts.Add(TEXT("Coins"), Burst(TEXT("Coin"), 22, 1000.f, 1.4f, 0.6f, 70.f, 1.6f));
	Bursts.Add(TEXT("Straw"), Burst(TEXT("Straw"), 18, 750.f, 0.85f, 0.7f, 44.f, 1.f));

	Pulses.Add(TEXT("DustRing"), Pulse(TEXT("DustRing"), FVector(0.5f, 0.5f, 1.4f), FVector(3.4f, 3.4f, 0.f), 0.45f));
	Pulses.Add(TEXT("SmallDustRing"), Pulse(TEXT("DustRing"), FVector(0.4f, 0.4f, 0.9f), FVector(1.7f, 1.7f, 0.f), 0.35f));
	Pulses.Add(TEXT("SmashFlash"), Pulse(TEXT("SmashStar"), FVector(0.6f, 0.4f, 0.4f), FVector(0.f, 2.3f, 2.3f), 0.22f));
	Pulses.Add(TEXT("SwordStroke"), Pulse(TEXT("SlashStroke"), FVector(0.3f, 1.f, 2.4f), FVector(1.5f, 1.5f, 0.f), 0.32f,
		FVector(60.f, 30.f, 15.f), FRotator(0.f, 62.f, -24.f)));
}

void UFlingFeelSettings::AddSounds()
{
	// Made by SourceArt/audio/build_audio.py; every S_<Name> there belongs to the presets listed here.
	const auto Give = [this](const TCHAR* PresetName, const TCHAR* Sound, float Volume, float PitchSpread = 0.05f) -> FFeelPreset&
	{
		FFeelPreset& Row = Presets.FindChecked(PresetName);
		Row.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/Audio/%s.%s"), Sound, Sound)));
		Row.Volume = Volume;
		Row.PitchRange = FVector2D(1.f - PitchSpread, 1.f + PitchSpread);
		return Row;
	};
	Give(TEXT("ChargeRelease"), TEXT("S_Release"), 0.8f);
	Give(TEXT("LaunchWeak"), TEXT("S_LaunchSoft"), 0.7f);
	Give(TEXT("LaunchGood"), TEXT("S_Launch"), 0.8f);
	Give(TEXT("LaunchGreat"), TEXT("S_Launch"), 1.f);
	Give(TEXT("LaunchPerfect"), TEXT("S_LaunchPerfect"), 1.f, 0.f);
	Give(TEXT("GuardHit"), TEXT("S_GuardHit"), 0.9f, 0.08f);
	Give(TEXT("CrateHit"), TEXT("S_CrateBreak"), 0.9f, 0.08f);
	Give(TEXT("HaystackBounce"), TEXT("S_HayBounce"), 0.9f);
	Give(TEXT("SpikeHit"), TEXT("S_Spikes"), 0.8f);
	Give(TEXT("MudSplat"), TEXT("S_Mud"), 0.9f, 0.1f);
	Give(TEXT("ShieldPickup"), TEXT("S_Shield"), 0.8f, 0.f);
	Give(TEXT("GroundImpactSmall"), TEXT("S_Thud"), 0.45f, 0.1f);
	Give(TEXT("GroundImpactBig"), TEXT("S_Thud"), 0.85f, 0.08f);
	Give(TEXT("Dash"), TEXT("S_Dash"), 0.8f);
	Give(TEXT("Slam"), TEXT("S_Slam"), 0.7f);
	Give(TEXT("SlamImpact"), TEXT("S_SlamImpact"), 1.f);
	Give(TEXT("Smash"), TEXT("S_Smash"), 0.9f);
	Give(TEXT("ComboPeak"), TEXT("S_Fanfare"), 0.6f, 0.f);
	Give(TEXT("BestPassed"), TEXT("S_Fanfare"), 0.8f, 0.f);
	Give(TEXT("NewBest"), TEXT("S_Fanfare"), 0.7f, 0.f);
	Give(TEXT("DemoEnd"), TEXT("S_Victory"), 1.f, 0.f);
	Give(TEXT("UpgradeBought"), TEXT("S_Upgrade"), 0.8f, 0.f).StreakSemitones = 1.f;
	Give(TEXT("JunctionFound"), TEXT("S_Fanfare"), 0.7f, 0.f);
	Give(TEXT("RoadPicked"), TEXT("S_Upgrade"), 0.8f, 0.f);
	Give(TEXT("Treasure"), TEXT("S_Victory"), 0.9f, 0.f);
	Give(TEXT("CannotAfford"), TEXT("S_Deny"), 0.6f, 0.f);
	Give(TEXT("ButtonPress"), TEXT("S_Press"), 0.6f, 0.03f);
	Give(TEXT("AimTick"), TEXT("S_Ratchet"), 0.25f, 0.04f);
	Give(TEXT("ChargeTick"), TEXT("S_Ratchet"), 0.5f, 0.02f).IntensitySemitones = 9.f;
	Give(TEXT("TallyDone"), TEXT("S_TallyDone"), 0.6f, 0.f);

	// Runs of these climb: coins up a scale, combo shouts from one to the next.
	Give(TEXT("CoinPickup"), TEXT("S_Coin"), 0.55f, 0.f).StreakSemitones = 1.f;
	Give(TEXT("TallyTick"), TEXT("S_Tick"), 0.35f, 0.02f);
	FFeelPreset& ComboUp = Give(TEXT("ComboUp"), TEXT("S_ComboUp"), 0.7f, 0.f);
	ComboUp.StreakSemitones = 2.f;
	ComboUp.StreakSeconds = 12.f;
}
