// The ways out of a junction, as the player sees them when flying up to it.
#pragma once

#include "CoreMinimal.h"

#include "FlingTurn.generated.h"

UENUM(BlueprintType)
enum class EFlingTurn : uint8
{
	Left,
	Forward,
	Right
};
