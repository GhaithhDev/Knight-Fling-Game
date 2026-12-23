#include "Knight/FlingKnightRig.h"

#include "Art/FlingModelComponent.h"
#include "Feel/FlingEasing.h"
#include "KnightFling.h"
#include "Settings/FlingRigSettings.h"

UFlingKnightRig::UFlingKnightRig()
{
	PrimaryComponentTick.bCanEverTick = false;
	Swing.Rest = 0.f;
	Swing.Reset();
}

void UFlingKnightRig::OnRegister()
{
	Super::OnRegister();
	if (Joints.IsEmpty() && !IsTemplate())
	{
		BuildJoints();
		SetPose(FlingPoses::Crouch, 0.f);
		Advance(0.f, false);
	}
}

void UFlingKnightRig::BuildJoints()
{
	TMap<FName, USceneComponent*> Built;
	for (const FFlingRigJoint& Joint : GetDefault<UFlingRigSettings>()->Joints)
	{
		USceneComponent* const* Parent = Built.Find(Joint.Parent);
		UFlingModelComponent* Model = UFlingModelComponent::Create(*GetOwner(), Parent ? **Parent : *this, Joint.Model, EFlingInk::Hero, FTransform(Joint.Offset));
		Built.Add(Joint.Name, Model);

		FJointState& State = Joints.AddDefaulted_GetRef();
		State.Component = Model;
		State.Name = Joint.Name;
		State.Drag = Joint.Drag;
	}
}

void UFlingKnightRig::SetPose(FName PoseName, float BlendSeconds)
{
	if (PoseName == CurrentPose)
	{
		return;
	}
	const FFlingRigPose* Pose = GetDefault<UFlingRigSettings>()->Poses.Find(PoseName);
	if (!Pose)
	{
		UE_LOG(LogFling, Warning, TEXT("Pose '%s' is not in the knight rig settings."), *PoseName.ToString());
		return;
	}
	CurrentPose = PoseName;
	BlendTime = 0.f;
	BlendDuration = BlendSeconds;
	for (FJointState& Joint : Joints)
	{
		const FRotator* Angle = Pose->Joints.Find(Joint.Name);
		Joint.From = Joint.Current;
		Joint.To = Angle ? Angle->Quaternion() : FQuat::Identity;
	}
}

void UFlingKnightRig::AddJolt(const FVector& VelocityChange)
{
	// The cloth keeps going the way the knight was: a stop throws it forward and up, a burst throws it back.
	const float Change = VelocityChange.Z + FMath::Abs(VelocityChange.X) * 0.5f;
	const float Amount = Change / GetDefault<UFlingRigSettings>()->DragFullSpeedChange;
	Swing.Set(FMath::Clamp(Swing.Value + Amount, -1.f, 1.f));
}

void UFlingKnightRig::Advance(float DeltaSeconds, bool bFlutter)
{
	const UFlingRigSettings* Settings = GetDefault<UFlingRigSettings>();
	BlendTime += DeltaSeconds;
	FlutterTime += DeltaSeconds;
	Swing.Tick(DeltaSeconds, Settings->DragSpringHz, Settings->DragSpringDamping);

	const float Alpha = BlendDuration > 0.f ? FlingEasing::Evaluate(EFlingEase::BackOut, BlendTime / BlendDuration) : 1.f;
	for (FJointState& Joint : Joints)
	{
		// Slerp past 1 on purpose: the overshoot of BackOut snaps limbs a little beyond the pose and back.
		Joint.Current = FQuat::Slerp_NotNormalized(Joint.From, Joint.To, Alpha).GetNormalized();
	}
	ApplyJoints(bFlutter ? 1.f : 0.f);
}

void UFlingKnightRig::ApplyJoints(float FlutterAmount)
{
	const UFlingRigSettings* Settings = GetDefault<UFlingRigSettings>();
	for (int32 Index = 0; Index < Joints.Num(); ++Index)
	{
		const FJointState& Joint = Joints[Index];
		FQuat Rotation = Joint.Current;
		if (Joint.Drag > 0.f)
		{
			// Each joint down the chain lags the one before, so the ripple travels to the tip.
			const float Phase = FlutterTime * Settings->FlutterHz * 2.f * PI - Index * 0.9f;
			const float Flutter = FMath::Sin(Phase) * Settings->FlutterDegrees * FlutterAmount;
			const float Pitch = Swing.Value * Settings->DragDegrees + Flutter;
			Rotation = FRotator(-Pitch * Joint.Drag, Flutter * 0.6f * Joint.Drag, 0.f).Quaternion() * Rotation;
		}
		Joint.Component->SetRelativeRotation(Rotation);
	}
}
