// The knight's joints and poses: which model hangs on which joint, and each pose's joint angles. The
// Blender previews keep a copy (SourceArt/blender/poses.py); change both together.
// Project Settings > Knight Fling > Knight Rig.
#pragma once

#include "CoreMinimal.h"
#include "Settings/FlingSettingsBase.h"

#include "FlingRigSettings.generated.h"

/** Poses the knight actor asks for by name. */
namespace FlingPoses
{
	inline const FName Crouch = TEXT("Crouch");
	inline const FName Flight = TEXT("Flight");
	inline const FName Dash = TEXT("Dash");
	inline const FName Slam = TEXT("Slam");
	inline const FName Landed = TEXT("Landed");
}

/** One joint of the knight and the model that turns with it. */
USTRUCT(BlueprintType)
struct FFlingRigJoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	FName Name;

	/** Joint this one hangs from; listed earlier. None for the pelvis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	FName Parent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	FName Model;

	/** Position from the parent joint, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	FVector Offset = FVector::ZeroVector;

	/** How much this joint trails behind sudden moves (0 = stiff, 1 = full). The plume and skirt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Joint")
	float Drag = 0.f;
};

/** A full-body pose. Joints it leaves out rest at zero. */
USTRUCT(BlueprintType)
struct FFlingRigPose
{
	GENERATED_BODY()

	/** Joint angles relative to the parent joint, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	TMap<FName, FRotator> Joints;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Knight Rig"))
class KNIGHTFLING_API UFlingRigSettings : public UFlingSettingsBase
{
	GENERATED_BODY()

public:
	UFlingRigSettings();

	UPROPERTY(Config, EditAnywhere, Category = "Rig", meta = (TitleProperty = "Name"))
	TArray<FFlingRigJoint> Joints;

	UPROPERTY(Config, EditAnywhere, Category = "Rig")
	TMap<FName, FFlingRigPose> Poses;

	/** Largest angle a dragging joint swings back, in degrees. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float DragDegrees = 65.f;

	/** Change of speed that gives the full swing, in cm/s. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float DragFullSpeedChange = 2200.f;

	/** The swing's spring: wobbles per second, and damping (0 = forever, 1 = no overshoot). */
	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float DragSpringHz = 2.2f;

	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float DragSpringDamping = 0.28f;

	/** Steady flutter of dragging joints while flying: degrees, and flutters per second. */
	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float FlutterDegrees = 7.f;

	UPROPERTY(Config, EditAnywhere, Category = "Follow Through")
	float FlutterHz = 2.6f;
};
