// The knight's body: one model per joint, held in named poses (crouched in the cup, flying, dashing,
// slamming, flat on his face). Poses blend into each other, and the plume and skirt swing on after a
// hard change of speed. The knight actor picks the pose; this only shows it.
// Reads Project Settings > Knight Fling > Knight Rig.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Feel/FlingSpring.h"

#include "FlingKnightRig.generated.h"

UCLASS()
class KNIGHTFLING_API UFlingKnightRig : public USceneComponent
{
	GENERATED_BODY()

public:
	UFlingKnightRig();

	/** Blends to a pose over BlendSeconds (0 = at once). Asking for the current pose does nothing. */
	void SetPose(FName PoseName, float BlendSeconds);

	/** Swings the plume and skirt: the knight's speed just changed by this much, in cm/s. */
	void AddJolt(const FVector& VelocityChange);

	/** Moves everything on by one frame. bFlutter ripples the cloth as if in the wind. */
	void Advance(float DeltaSeconds, bool bFlutter);

protected:
	/** Builds the body here, so the knight also shows in the editor. */
	virtual void OnRegister() override;

private:
	struct FJointState
	{
		USceneComponent* Component = nullptr;
		FName Name;
		float Drag = 0.f;
		FQuat From = FQuat::Identity;
		FQuat To = FQuat::Identity;
		FQuat Current = FQuat::Identity;
	};

	void BuildJoints();
	void ApplyJoints(float FlutterAmount);

	/** Components stay alive through the owning actor; this list only orders them. */
	TArray<FJointState> Joints;

	FName CurrentPose;
	float BlendTime = 0.f;
	float BlendDuration = 0.f;
	float FlutterTime = 0.f;

	/** Swing of the dragging joints, -1 to 1: up and down (pitch), and back. */
	FFlingSpring Swing;
};
