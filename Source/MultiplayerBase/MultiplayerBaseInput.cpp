#include "MultiplayerBaseInput.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* NewAction(UObject* Outer, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer);
		Action->ValueType = ValueType;
		return Action;
	}

	/** A key only reads X. Swizzling sends it to Y (forward), negating reverses it. */
	void MapMoveKey(UInputMappingContext* Context, const UInputAction* Action, FKey Key, bool bToY, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bToY)
		{
			// The default order, YXZ, swaps X and Y.
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}
} // namespace

FMultiplayerBaseInput FMultiplayerBaseInput::Create(UObject* Outer)
{
	FMultiplayerBaseInput Input;
	Input.Move = NewAction(Outer, EInputActionValueType::Axis2D);
	Input.Look = NewAction(Outer, EInputActionValueType::Axis2D);
	Input.Jump = NewAction(Outer, EInputActionValueType::Boolean);
	Input.Zoom = NewAction(Outer, EInputActionValueType::Axis1D);
	Input.ToggleView = NewAction(Outer, EInputActionValueType::Boolean);
	Input.Context = NewObject<UInputMappingContext>(Outer);

	MapMoveKey(Input.Context, Input.Move, EKeys::W, true, false);
	MapMoveKey(Input.Context, Input.Move, EKeys::S, true, true);
	MapMoveKey(Input.Context, Input.Move, EKeys::D, false, false);
	MapMoveKey(Input.Context, Input.Move, EKeys::A, false, true);

	// The engine's pitch scale is negative, so only Y is flipped for "mouse up looks up".
	UInputModifierNegate* FlipY = NewObject<UInputModifierNegate>(Input.Context);
	FlipY->bX = false;
	FlipY->bZ = false;
	Input.Context->MapKey(Input.Look, EKeys::Mouse2D).Modifiers.Add(FlipY);

	Input.Context->MapKey(Input.Jump, EKeys::SpaceBar);
	Input.Context->MapKey(Input.Zoom, EKeys::MouseWheelAxis);
	Input.Context->MapKey(Input.ToggleView, EKeys::V);
	return Input;
}
