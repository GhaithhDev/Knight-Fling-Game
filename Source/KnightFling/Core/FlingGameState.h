// Everything the UI needs to show about the current run, in one place: the phase, the run's stats,
// the power meter, ability charges, the combo, the zone, and the last run's payout. The game mode writes it;
// widgets read it each frame and listen to its events for one-off moments (a grade, a new zone,
// coins gained, a smash, passing the best distance).
#pragma once

#include "CoreMinimal.h"
#include "Core/FlingTypes.h"
#include "GameFramework/GameStateBase.h"
#include "Settings/FlingLaunchSettings.h"

#include "FlingGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlingPhaseChanged, EFlingPhase, NewPhase, EFlingPhase, OldPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlingLaunchGraded, const FLaunchGrade&, Grade);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlingZoneEntered, int32, ZoneIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlingCoinsGained, int32, Amount, FVector, WorldLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlingChargesChanged, int32, Charges, int32, MaxCharges);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlingComboChanged, int32, Count, int32, Multiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlingSmash, FVector, WorldLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlingBestPassed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlingJunctionFound, FName, JunctionId);

UCLASS()
class KNIGHTFLING_API AFlingGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	EFlingPhase GetPhase() const { return Phase; }
	const FFlingRunStats& GetRunStats() const { return RunStats; }
	float GetMeterValue() const { return MeterValue; }
	int32 GetCharges() const { return Charges; }
	int32 GetMaxCharges() const { return MaxCharges; }
	int32 GetZoneIndex() const { return ZoneIndex; }
	int32 GetComboCount() const { return ComboCount; }
	/** Share of the time left to keep the combo, 1 to 0. */
	float GetComboTimeShare() const { return ComboTimeShare; }
	/** Where the knight is along the route, in lane space (see FFlingRoute), in cm; after a run, where he landed. */
	const FVector& GetLanePosition() const { return LanePosition; }
	const FFlingRunReward& GetLastReward() const { return LastReward; }

	// Written by the game mode only.
	void SetPhase(EFlingPhase NewPhase);
	void ResetRun(int32 InMaxCharges, FName RoadId);
	void ReportJunctionFound(FName JunctionId);
	void SetMeterValue(float Value) { MeterValue = Value; }
	void SetFlightProgress(const FVector& NewLanePosition);
	void EnterZone(int32 NewZoneIndex);
	void AddRunCoins(int32 Amount, const FVector& WorldLocation);
	void AddBonk();
	void SetCombo(int32 Count, int32 Multiplier, float TimeShare);
	void ReportSmash(const FVector& WorldLocation) { OnSmash.Broadcast(WorldLocation); }
	void ReportBestPassed() { OnBestPassed.Broadcast(); }
	void SetLaunchGrade(const FLaunchGrade& Grade);
	void SetCharges(int32 NewCharges);
	void SetLastReward(const FFlingRunReward& Reward) { LastReward = Reward; }

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingPhaseChanged OnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingLaunchGraded OnLaunchGraded;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingZoneEntered OnZoneEntered;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingCoinsGained OnCoinsGained;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingChargesChanged OnChargesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingComboChanged OnComboChanged;

	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingSmash OnSmash;

	/** Once per run, as the knight flies past the best distance so far. */
	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingBestPassed OnBestPassed;

	/** The knight flew past a junction nobody had reached before. */
	UPROPERTY(BlueprintAssignable, Category = "Run")
	FOnFlingJunctionFound OnJunctionFound;

private:
	EFlingPhase Phase = EFlingPhase::None;
	FFlingRunStats RunStats;
	FFlingRunReward LastReward;
	FVector LanePosition = FVector::ZeroVector;
	float MeterValue = 0.f;
	int32 Charges = 0;
	int32 MaxCharges = 0;
	int32 ZoneIndex = 0;
	int32 ComboCount = 0;
	float ComboTimeShare = 0.f;
};
