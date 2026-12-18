#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/AutomationTest.h"
#include "MultiplayerBaseCharacter.h"
#include "Rules/CameraRules.h"

#if WITH_DEV_AUTOMATION_TESTS

// FR-11.b: the mouse wheel moves the camera nearer or farther, between a minimum and a maximum.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraZoomTest, "MultiplayerBase.Camera.ZoomStaysInLimits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCameraZoomTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("wheel up comes nearer"), FCameraRules::Zoom(400.0f, 1.0f), 350.0f);
	TestEqual(TEXT("wheel down goes farther"), FCameraRules::Zoom(400.0f, -1.0f), 450.0f);
	TestEqual(TEXT("not nearer than the minimum"), FCameraRules::Zoom(150.0f, 1.0f), 150.0f);
	TestEqual(TEXT("not farther than the maximum"), FCameraRules::Zoom(600.0f, -1.0f), 600.0f);
	TestEqual(TEXT("a fast spin stops at the limit"), FCameraRules::Zoom(400.0f, -100.0f), 600.0f);
	return true;
}

// FR-11.a, FR-11.b, FR-11.c: third-person first, the wheel moves it, and the toggle goes there and back.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCameraViewTest, "MultiplayerBase.Camera.ViewToggles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCameraViewTest::RunTest(const FString& Parameters)
{
	AMultiplayerBaseCharacter* Character = NewObject<AMultiplayerBaseCharacter>(GetTransientPackage());
	const USpringArmComponent* Arm = Character->FindComponentByClass<USpringArmComponent>();
	TInlineComponentArray<UStaticMeshComponent*> Shapes(Character);
	if (!TestNotNull(TEXT("camera arm"), Arm) || !TestTrue(TEXT("has shapes"), Shapes.Num() > 0))
	{
		return false;
	}

	const auto TestOwnBodyHidden = [this, &Shapes](bool bHidden) {
		for (const UStaticMeshComponent* Shape : Shapes)
		{
			// Owner-no-see hides a shape from its own player only; everyone else still sees it.
			TestEqual(TEXT("own body hidden from own camera"), static_cast<bool>(Shape->bOwnerNoSee), bHidden);
			TestTrue(TEXT("still visible to others"), Shape->GetVisibleFlag());
		}
	};

	const FVector ThirdPersonAt = Arm->GetRelativeLocation();
	TestEqual(TEXT("starts behind the player"), Arm->TargetArmLength, FCameraRules::DefaultDistance);
	TestOwnBodyHidden(false);

	Character->ZoomCamera(1.0f);
	TestEqual(TEXT("zoomed in"), Arm->TargetArmLength, 350.0f);

	Character->ToggleView();
	TestEqual(TEXT("first-person is at the eyes"), Arm->TargetArmLength, 0.0f);
	TestEqual(TEXT("eye height"), static_cast<float>(Arm->GetRelativeLocation().Z), Character->BaseEyeHeight);
	TestOwnBodyHidden(true);

	Character->ZoomCamera(-1.0f);
	TestEqual(TEXT("the wheel does nothing in first-person"), Arm->TargetArmLength, 0.0f);

	Character->ToggleView();
	TestEqual(TEXT("back at the chosen distance"), Arm->TargetArmLength, 350.0f);
	TestEqual(TEXT("back where it was"), Arm->GetRelativeLocation(), ThirdPersonAt);
	TestOwnBodyHidden(false);
	TestTrue(TEXT("the camera stops at walls"), static_cast<bool>(Arm->bDoCollisionTest));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
