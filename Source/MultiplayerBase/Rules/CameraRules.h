#pragma once

#include "CoreMinimal.h"

/** How far the third-person camera sits (FR-11). Plain C++ so that it can be tested without a world (D-7). */
struct FCameraRules
{
	static constexpr float MinDistance = 150.0f;
	static constexpr float MaxDistance = 600.0f;
	static constexpr float DefaultDistance = 400.0f;
	/** How far one notch of the mouse wheel moves the camera, in cm. */
	static constexpr float Step = 50.0f;

	/** The distance after turning the wheel; positive steps (wheel up) come nearer. */
	static float Zoom(float Distance, float WheelSteps);
};
