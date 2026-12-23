// Builds the game's Enhanced Input actions and mapping context at startup from the key lists in
// Project Settings > Knight Fling > Controls, so controls are rebindable without editing assets.
#pragma once

#include "CoreMinimal.h"

#include "FlingInputBuilder.generated.h"

class UInputAction;
class UInputMappingContext;

USTRUCT()
struct FFlingInputActions
{
	GENERATED_BODY()

	/** Wind up, release, dash, skip and continue. A button. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Primary;

	/** Shield slam. A button. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Slam;

	/** Aim tilt, -1 (down) to 1 (up). */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Aim;

	/** Steer, -1 (left) to 1 (right). */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Steer;

	/** Music off and on. A button. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Music;

	/** Pause and resume; also heard while paused. A button. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Pause;

	/** Open and close the map; also heard while paused. A button. */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> Map;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Context;
};

namespace FlingInputBuilder
{
	/** Creates the actions and maps every configured key to them. Outer owns the new objects. */
	FFlingInputActions Build(UObject& Outer);
}
