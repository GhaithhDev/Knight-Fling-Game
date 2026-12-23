#include "Settings/FlingRigSettings.h"

namespace
{
	FFlingRigJoint Joint(const TCHAR* Name, const TCHAR* Parent, const TCHAR* Model, const FVector& Offset, float Drag = 0.f)
	{
		FFlingRigJoint Result;
		Result.Name = Name;
		Result.Parent = Parent;
		Result.Model = Model;
		Result.Offset = Offset;
		Result.Drag = Drag;
		return Result;
	}

	FFlingRigPose Pose(TMap<FName, FRotator> Joints)
	{
		FFlingRigPose Result;
		Result.Joints = MoveTemp(Joints);
		return Result;
	}
}

UFlingRigSettings::UFlingRigSettings()
{
	Joints = {
		Joint(TEXT("Pelvis"), TEXT("None"), TEXT("KnightTorso"), FVector(0.f, 0.f, 0.f)),
		Joint(TEXT("Skirt"), TEXT("Pelvis"), TEXT("KnightSkirt"), FVector(0.f, 0.f, 0.f), 0.3f),
		Joint(TEXT("Head"), TEXT("Pelvis"), TEXT("KnightHelmet"), FVector(0.f, 0.f, 45.f)),
		Joint(TEXT("PlumeRoot"), TEXT("Head"), TEXT("KnightPlumeRoot"), FVector(-7.f, 0.f, 33.5f), 0.45f),
		Joint(TEXT("PlumeMid"), TEXT("PlumeRoot"), TEXT("KnightPlumeMid"), FVector(-26.f, 0.f, 5.6f), 0.8f),
		Joint(TEXT("PlumeTip"), TEXT("PlumeMid"), TEXT("KnightPlumeTip"), FVector(-27.f, 0.f, -8.6f), 1.f),
		Joint(TEXT("ShoulderL"), TEXT("Pelvis"), TEXT("KnightUpperArm"), FVector(0.f, -23.f, 34.f)),
		Joint(TEXT("ElbowL"), TEXT("ShoulderL"), TEXT("KnightForearmL"), FVector(0.f, 0.f, -30.f)),
		Joint(TEXT("ShoulderR"), TEXT("Pelvis"), TEXT("KnightUpperArm"), FVector(0.f, 23.f, 34.f)),
		Joint(TEXT("ElbowR"), TEXT("ShoulderR"), TEXT("KnightForearmR"), FVector(0.f, 0.f, -30.f)),
		Joint(TEXT("HipL"), TEXT("Pelvis"), TEXT("KnightThigh"), FVector(0.f, -10.5f, -8.f)),
		Joint(TEXT("KneeL"), TEXT("HipL"), TEXT("KnightShin"), FVector(0.f, 0.f, -54.f)),
		Joint(TEXT("HipR"), TEXT("Pelvis"), TEXT("KnightThigh"), FVector(0.f, 10.5f, -8.f)),
		Joint(TEXT("KneeR"), TEXT("HipR"), TEXT("KnightShin"), FVector(0.f, 0.f, -54.f)),
	};

	Poses.Add(TEXT("Crouch"), Pose({
		{ TEXT("Pelvis"), FRotator(-34.f, 0.f, 0.f) },
		{ TEXT("Head"), FRotator(26.f, 0.f, 0.f) },
		{ TEXT("PlumeRoot"), FRotator(14.f, 68.f, 0.f) },
		{ TEXT("PlumeMid"), FRotator(4.f, 10.f, 0.f) },
		{ TEXT("ShoulderL"), FRotator(42.f, -7.f, 51.f) },
		{ TEXT("ElbowL"), FRotator(18.f, 44.f, -9.f) },
		{ TEXT("ShoulderR"), FRotator(37.f, 13.f, -44.f) },
		{ TEXT("ElbowR"), FRotator(9.f, 52.f, 23.f) },
		{ TEXT("HipL"), FRotator(104.f, -26.f, 0.f) },
		{ TEXT("KneeL"), FRotator(-128.f, 0.f, 0.f) },
		{ TEXT("HipR"), FRotator(104.f, 26.f, 0.f) },
		{ TEXT("KneeR"), FRotator(-128.f, 0.f, 0.f) },
		{ TEXT("Skirt"), FRotator(-30.f, 0.f, 0.f) },
	}));

	Poses.Add(TEXT("Flight"), Pose({
		{ TEXT("Pelvis"), FRotator(-66.f, 0.f, 0.f) },
		{ TEXT("Head"), FRotator(50.f, 0.f, 0.f) },
		{ TEXT("PlumeRoot"), FRotator(18.f, 62.f, 0.f) },
		{ TEXT("PlumeMid"), FRotator(6.f, 12.f, 0.f) },
		{ TEXT("ShoulderL"), FRotator(78.f, 14.f, 87.f) },
		{ TEXT("ElbowL"), FRotator(7.f, 59.f, -2.f) },
		{ TEXT("ShoulderR"), FRotator(72.f, 31.f, -43.f) },
		{ TEXT("ElbowR"), FRotator(-19.f, 38.f, 0.f) },
		{ TEXT("HipL"), FRotator(-12.f, -12.f, 6.f) },
		{ TEXT("KneeL"), FRotator(-14.f, 0.f, 0.f) },
		{ TEXT("HipR"), FRotator(-4.f, 12.f, -6.f) },
		{ TEXT("KneeR"), FRotator(-22.f, 0.f, 0.f) },
		{ TEXT("Skirt"), FRotator(-16.f, 0.f, 0.f) },
	}));

	Poses.Add(TEXT("Dash"), Pose({
		{ TEXT("Pelvis"), FRotator(-76.f, 0.f, 0.f) },
		{ TEXT("Head"), FRotator(62.f, 0.f, 0.f) },
		{ TEXT("PlumeRoot"), FRotator(14.f, 40.f, 0.f) },
		{ TEXT("ShoulderL"), FRotator(54.f, -72.f, 4.f) },
		{ TEXT("ElbowL"), FRotator(5.f, 62.f, -9.f) },
		{ TEXT("ShoulderR"), FRotator(60.f, -85.f, -175.f) },
		{ TEXT("ElbowR"), FRotator(-20.f, -13.f, -12.f) },
		{ TEXT("HipL"), FRotator(-6.f, -6.f, 0.f) },
		{ TEXT("KneeL"), FRotator(-6.f, 0.f, 0.f) },
		{ TEXT("HipR"), FRotator(-6.f, 6.f, 0.f) },
		{ TEXT("KneeR"), FRotator(-10.f, 0.f, 0.f) },
	}));

	Poses.Add(TEXT("Slam"), Pose({
		{ TEXT("Pelvis"), FRotator(-24.f, 0.f, 0.f) },
		{ TEXT("Head"), FRotator(-14.f, 0.f, 0.f) },
		{ TEXT("PlumeRoot"), FRotator(60.f, 20.f, 0.f) },
		{ TEXT("ShoulderL"), FRotator(45.f, 5.f, 21.f) },
		{ TEXT("ElbowL"), FRotator(-15.f, -28.f, -90.f) },
		{ TEXT("ShoulderR"), FRotator(41.f, 14.f, -113.f) },
		{ TEXT("ElbowR"), FRotator(-38.f, -137.f, 15.f) },
		{ TEXT("HipL"), FRotator(84.f, -16.f, 0.f) },
		{ TEXT("KneeL"), FRotator(-104.f, 0.f, 0.f) },
		{ TEXT("HipR"), FRotator(60.f, 16.f, 0.f) },
		{ TEXT("KneeR"), FRotator(-110.f, 0.f, 0.f) },
	}));

	Poses.Add(TEXT("Landed"), Pose({
		{ TEXT("Pelvis"), FRotator(-88.f, 0.f, 0.f) },
		{ TEXT("Head"), FRotator(30.f, 14.f, 0.f) },
		{ TEXT("PlumeRoot"), FRotator(30.f, 74.f, 0.f) },
		{ TEXT("PlumeMid"), FRotator(-20.f, 0.f, 0.f) },
		{ TEXT("ShoulderL"), FRotator(0.f, 0.f, 96.f) },
		{ TEXT("ElbowL"), FRotator(0.f, 0.f, 10.f) },
		{ TEXT("ShoulderR"), FRotator(10.f, 0.f, -100.f) },
		{ TEXT("ElbowR"), FRotator(10.f, 0.f, 0.f) },
		{ TEXT("HipL"), FRotator(0.f, -16.f, 14.f) },
		{ TEXT("KneeL"), FRotator(-8.f, 0.f, 0.f) },
		{ TEXT("HipR"), FRotator(0.f, 16.f, -14.f) },
		{ TEXT("KneeR"), FRotator(-34.f, 0.f, 0.f) },
		{ TEXT("Skirt"), FRotator(-10.f, 0.f, 0.f) },
	}));
}
