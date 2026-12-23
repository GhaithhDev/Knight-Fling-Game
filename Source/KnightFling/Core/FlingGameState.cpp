#include "Core/FlingGameState.h"

#include "Core/FlingUnits.h"

void AFlingGameState::SetPhase(EFlingPhase NewPhase)
{
	if (NewPhase == Phase)
	{
		return;
	}
	const EFlingPhase OldPhase = Phase;
	Phase = NewPhase;
	OnPhaseChanged.Broadcast(NewPhase, OldPhase);
}

void AFlingGameState::ResetRun(int32 InMaxCharges, FName RoadId)
{
	RunStats = FFlingRunStats();
	RunStats.RoadId = RoadId;
	LanePosition = FVector::ZeroVector;
	MeterValue = 0.f;
	ZoneIndex = 0;
	SetCombo(0, 1, 0.f);
	MaxCharges = InMaxCharges;
	SetCharges(InMaxCharges);
	OnChargesChanged.Broadcast(Charges, MaxCharges);
}

void AFlingGameState::SetFlightProgress(const FVector& NewLanePosition)
{
	LanePosition = NewLanePosition;
	RunStats.DistanceMeters = FMath::Max<float>(RunStats.DistanceMeters, LanePosition.X / FlingUnits::CmPerMeter);
	RunStats.MaxHeightMeters = FMath::Max<float>(RunStats.MaxHeightMeters, LanePosition.Z / FlingUnits::CmPerMeter);
}

void AFlingGameState::EnterZone(int32 NewZoneIndex)
{
	if (NewZoneIndex == ZoneIndex)
	{
		return;
	}
	ZoneIndex = NewZoneIndex;
	OnZoneEntered.Broadcast(ZoneIndex);
}

void AFlingGameState::AddRunCoins(int32 Amount, const FVector& WorldLocation)
{
	if (Amount <= 0)
	{
		return;
	}
	RunStats.CoinsCollected += Amount;
	OnCoinsGained.Broadcast(Amount, WorldLocation);
}

void AFlingGameState::ReportJunctionFound(FName JunctionId)
{
	RunStats.FoundJunctions.Add(JunctionId);
	OnJunctionFound.Broadcast(JunctionId);
}

void AFlingGameState::AddBonk()
{
	RunStats.Bonks += 1;
}

void AFlingGameState::SetLaunchGrade(const FLaunchGrade& Grade)
{
	RunStats.LaunchGrade = Grade.Id;
	OnLaunchGraded.Broadcast(Grade);
}

void AFlingGameState::SetCharges(int32 NewCharges)
{
	if (NewCharges == Charges)
	{
		return;
	}
	Charges = NewCharges;
	OnChargesChanged.Broadcast(Charges, MaxCharges);
}

void AFlingGameState::SetCombo(int32 Count, int32 Multiplier, float TimeShare)
{
	ComboTimeShare = TimeShare;
	if (Count == ComboCount)
	{
		return;
	}
	ComboCount = Count;
	RunStats.BestCombo = FMath::Max(RunStats.BestCombo, Count);
	OnComboChanged.Broadcast(Count, Multiplier);
}
