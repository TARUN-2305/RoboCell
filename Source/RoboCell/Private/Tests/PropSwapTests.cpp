#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "RoboCellEnvironment.h"
#include "Engine/StaticMesh.h"

// docs/06: the prop swap table maps a prop id to a replacement mesh with no code changes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoboCellPropSwap,"RoboCell.Sim.PropSwap",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRoboCellPropSwap::RunTest(const FString&) {
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (!TestNotNull(TEXT("Engine cube"),Cube) || !TestNotNull(TEXT("Engine sphere"),Sphere)) return false;
    auto* Table=NewObject<UPropSwapTable>();
    FFactoryBatch Carton, Drum;
    Carton.PropId=TEXT("carton"); Carton.Mesh=Cube;
    Drum.PropId=TEXT("steel_drum"); Drum.Mesh=Cube;
    TestTrue(TEXT("No mapping keeps the kit mesh"),Table->Resolve(Carton)==Cube);
    Table->Meshes.Add(TEXT("carton"),Sphere);
    TestTrue(TEXT("Mapped id is replaced"),Table->Resolve(Carton)==Sphere);
    TestTrue(TEXT("Other ids are untouched"),Table->Resolve(Drum)==Cube);
    Table->Meshes.Add(TEXT("steel_drum"),nullptr);
    TestTrue(TEXT("Empty mapping falls back to the kit mesh"),Table->Resolve(Drum)==Cube);

    // Fit maps any replacement's bounds onto the kit shape, so layout sizes and clearances stay true.
    TestTrue(TEXT("Kit mesh is not refitted"),UPropSwapTable::Fit(Cube,Cube).Equals(FTransform::Identity));
    const FBox Kit=Cube->GetBoundingBox();
    for (const TCHAR* Path:{TEXT("/Engine/EngineMeshes/s_cube_1cm.s_cube_1cm"),TEXT("/Engine/EngineMeshes/SM_MatPreviewMesh_01.SM_MatPreviewMesh_01")}) {
        const UStaticMesh* Art=LoadObject<UStaticMesh>(nullptr,Path);
        if (!TestNotNull(Path,Art)) continue;
        const FBox Fitted=Art->GetBoundingBox().TransformBy(UPropSwapTable::Fit(Cube,Art));
        TestTrue(*FString::Printf(TEXT("%s fills the kit box (%s vs %s)"),Path,*Fitted.ToString(),*Kit.ToString()),
            Fitted.Min.Equals(Kit.Min,.01) && Fitted.Max.Equals(Kit.Max,.01));
    }

    // The generated layouts must route through a swap table and give every batch an id.
    for (const TCHAR* Name:{TEXT("Campus"),TEXT("Hall"),TEXT("Cell"),TEXT("Exterior")}) {
        const FString Path=FString::Printf(TEXT("/Game/RoboCell/Data/Environment/DA_Factory_%s.DA_Factory_%s"),Name,Name);
        const auto* Layout=LoadObject<UEnvironmentLayoutAsset>(nullptr,*Path);
        if (!TestNotNull(*FString::Printf(TEXT("%s layout"),Name),Layout)) continue;
        TestNotNull(*FString::Printf(TEXT("%s swap table"),Name),Layout->Swaps.Get());
        for (const auto& Batch:Layout->Batches)
            TestFalse(*FString::Printf(TEXT("%s batch has a prop id"),Name),Batch.PropId.IsNone());
    }
    return !HasAnyErrors();
}
#endif
