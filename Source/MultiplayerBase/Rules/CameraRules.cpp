#include "Rules/CameraRules.h"

float FCameraRules::Zoom(float Distance, float WheelSteps)
{
	return FMath::Clamp(Distance - WheelSteps * Step, MinDistance, MaxDistance);
}
