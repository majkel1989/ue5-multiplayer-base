#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/AutomationTest.h"
#include "MultiplayerBaseCharacter.h"
#include "MultiplayerBaseGameMode.h"
#include "MultiplayerBaseInput.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** What the axis reads while the key is held, after the mapping's modifiers. */
	FVector AxisFor(const FMultiplayerBaseInput& Input, const UInputAction* Action, const FKey& Key, FVector Raw)
	{
		for (const FEnhancedActionKeyMapping& Mapping : Input.Context->GetMappings())
		{
			if (Mapping.Action == Action && Mapping.Key == Key)
			{
				FInputActionValue Value(Action->ValueType, Raw);
				for (UInputModifier* Modifier : Mapping.Modifiers)
				{
					Value = Modifier->ModifyRaw(nullptr, Value, 0.0f);
				}
				return Value.Get<FVector>();
			}
		}
		return FVector::ZeroVector;
	}
} // namespace

// FR-4.a: move, look and jump with keyboard and mouse.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputBindingTest, "MultiplayerBase.Input.KeyboardAndMouse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputBindingTest::RunTest(const FString& Parameters)
{
	const FMultiplayerBaseInput Input = FMultiplayerBaseInput::Create(GetTransientPackage());
	if (!TestNotNull(TEXT("mapping context"), Input.Context.Get()))
	{
		return false;
	}

	const FVector Pressed(1, 0, 0);
	TestEqual(TEXT("W is forward"), AxisFor(Input, Input.Move, EKeys::W, Pressed), FVector(0, 1, 0));
	TestEqual(TEXT("S is back"), AxisFor(Input, Input.Move, EKeys::S, Pressed), FVector(0, -1, 0));
	TestEqual(TEXT("D is right"), AxisFor(Input, Input.Move, EKeys::D, Pressed), FVector(1, 0, 0));
	TestEqual(TEXT("A is left"), AxisFor(Input, Input.Move, EKeys::A, Pressed), FVector(-1, 0, 0));
	// The engine's pitch scale is negative, so Y is flipped here for "mouse up looks up".
	TestEqual(TEXT("mouse looks"), AxisFor(Input, Input.Look, EKeys::Mouse2D, FVector(1, 1, 0)), FVector(1, -1, 0));
	TestEqual(TEXT("space jumps"), AxisFor(Input, Input.Jump, EKeys::SpaceBar, Pressed), FVector(1, 0, 0));
	// FR-11.b and FR-11.c.
	TestEqual(TEXT("wheel zooms"), AxisFor(Input, Input.Zoom, EKeys::MouseWheelAxis, Pressed), FVector(1, 0, 0));
	TestEqual(TEXT("V changes the view"), AxisFor(Input, Input.ToggleView, EKeys::V, Pressed), FVector(1, 0, 0));
	return true;
}

// FR-4.b: others see a player move, and the visible shapes follow the engine's network smoothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterReplicationTest, "MultiplayerBase.Character.ReplicatesAndSmooths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCharacterReplicationTest::RunTest(const FString& Parameters)
{
	const AMultiplayerBaseCharacter* Character = GetDefault<AMultiplayerBaseCharacter>();
	TestTrue(TEXT("replicates"), Character->GetIsReplicated());
	TestTrue(TEXT("replicates movement"), Character->IsReplicatingMovement());
	TestTrue(TEXT("spawns even if the spot is taken"),
		Character->SpawnCollisionHandlingMethod ==
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	TInlineComponentArray<UStaticMeshComponent*> Shapes(Character);
	TestTrue(TEXT("has visible shapes"), Shapes.Num() > 0);
	for (const UStaticMeshComponent* Shape : Shapes)
	{
		// Only GetMesh() is smoothed between network updates, so every shape must hang off it.
		TestTrue(TEXT("shape follows GetMesh"), Shape->GetAttachParent() == Character->GetMesh());
		TestNotNull(TEXT("shape has a mesh"), Shape->GetStaticMesh().Get());
		TestTrue(TEXT("shape does not collide"), Shape->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	}

	TestTrue(TEXT("the game mode spawns this character"),
		GetDefault<AMultiplayerBaseGameMode>()->DefaultPawnClass == AMultiplayerBaseCharacter::StaticClass());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
