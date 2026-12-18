#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Proves that the test run reaches this module's tests and reads the project's config.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSmokeTest, "MultiplayerBase.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSmokeTest::RunTest(const FString& Parameters)
{
	const IConsoleVariable* UseIris = IConsoleManager::Get().FindConsoleVariable(TEXT("net.Iris.UseIrisReplication"));
	if (!TestNotNull(TEXT("net.Iris.UseIrisReplication exists"), UseIris))
	{
		return false;
	}

	// Decision D-6: the established replication system, not Iris.
	return TestEqual(TEXT("net.Iris.UseIrisReplication"), UseIris->GetInt(), 0);
}

#endif // WITH_DEV_AUTOMATION_TESTS
