#include "Modules/ModuleManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellModuleTest, "RoboCell.Core.ModuleLoaded",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRoboCellModuleTest::RunTest(const FString& Parameters)
{
    return TestTrue(TEXT("Simulation core loaded at startup"),
        FModuleManager::Get().IsModuleLoaded(TEXT("RoboCellCore")));
}
#endif
