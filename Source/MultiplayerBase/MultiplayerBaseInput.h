#pragma once

#include "CoreMinimal.h"

#include "MultiplayerBaseInput.generated.h"

class UInputAction;
class UInputMappingContext;

/** The player's controls, built in code so that no editor asset is needed. */
USTRUCT()
struct FMultiplayerBaseInput
{
	GENERATED_BODY()

	/** X is right, Y is forward. */
	UPROPERTY()
	TObjectPtr<UInputAction> Move;

	/** X turns, Y pitches. */
	UPROPERTY()
	TObjectPtr<UInputAction> Look;

	UPROPERTY()
	TObjectPtr<UInputAction> Jump;

	/** Positive is the wheel turned up. */
	UPROPERTY()
	TObjectPtr<UInputAction> Zoom;

	UPROPERTY()
	TObjectPtr<UInputAction> ToggleView;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Context;

	static FMultiplayerBaseInput Create(UObject* Outer);
};
