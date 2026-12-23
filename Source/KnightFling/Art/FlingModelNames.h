// Names of the models the code refers to. Each is a mesh called SM_<Name> in /Game/Art/Meshes, built by
// SourceArt/blender (see SourceArt/README.md). Models only used by data (obstacle rows, scenery) are
// named in their settings instead.
#pragma once

#include "CoreMinimal.h"

namespace FlingModels
{
	inline const FName CatapultBase = TEXT("CatapultBase");
	inline const FName CatapultArm = TEXT("CatapultArm");
	inline const FName AimArrow = TEXT("AimArrow");
	inline const FName DistanceSign = TEXT("DistanceSign");
	inline const FName BestFlag = TEXT("BestFlag");
	inline const FName SpeedLine = TEXT("SpeedLine");
	inline const FName LandingRing = TEXT("LandingRing");
	inline const FName SignLeft = TEXT("SignLeft");
	inline const FName SignForward = TEXT("SignForward");
	inline const FName SignRight = TEXT("SignRight");
	inline const FName RoadBarrier = TEXT("RoadBarrier");
}
