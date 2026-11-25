# Installed engine research · 2026-11-22

Engine/Build/Build.version identifies 5.8.4, changelist 58902052. Paths below are relative to Engine. These are local declarations checked during recon. Runtime behaviour still requires a successful editor build.

| Feature | Installed source or example | Finding |
|---|---|---|
| Enhanced Input | Plugins/EnhancedInput/Source/EnhancedInput/Public/EnhancedInputComponent.h:482 | BindAction takes action, trigger event, object and handler |
| CommonUI | Plugins/Runtime/CommonUI/Source/CommonUI/Public/CommonActivatableWidget.h:52 | ActivateWidget is exposed |
| Procedural geometry | Plugins/Runtime/ProceduralMeshComponent/Source/ProceduralMeshComponent/Public/ProceduralMeshComponent.h:193 | CreateMeshSection_LinearColor accepts geometry, vertex colours, tangents and a collision switch |
| Dynamic meshes | Source/Runtime/GeometryFramework/Public/Components/DynamicMeshComponent.h:171 | UDynamicMeshComponent is available |
| Automation | Source/Runtime/Core/Public/Misc/AutomationTest.h:4297 | Simple automation macro takes class, name and flags. See same header for BEGIN_DEFINE_SPEC |
| Niagara | Plugins/FX/Niagara/Source/Niagara/Public/NiagaraFunctionLibrary.h:93 | SpawnSystemAtLocation exposes pooling and pre-cull controls |
| MetaSounds | Plugins/Runtime/Metasound/Source/MetasoundEngine/Public/MetasoundSource.h:89 | UMetaSoundSource derives from USoundWaveProcedural |
| Saves | Source/Runtime/Engine/Classes/Kismet/GameplayStatics.h:1155–1167 | Sync and async slot writes exist. Backup/migration need application logic |
| Screenshots | Source/Runtime/Engine/Public/UnrealClient.h:219 | FScreenshotRequest takes filename, show-UI and suffix switches. Visual tests need a real RHI |
| Python | Plugins/Experimental/PythonScriptPlugin/Source/PythonScriptPlugin/Private/PythonScriptCommandlet.h | Commandlet is installed. EditorToolset test_scene.py uses the level editor subsystem new_level method |
| Build | ../Templates/TP_Blank/Source | Target uses BuildSettingsVersion.V7 and Unreal5_8 include order |
| Win64 SDK | Config/Windows/Windows_SDK.json | Preferred SDK 10.0.22621.0. VS 2022 17.14 MSVC 14.44.35211+ in family 14.44 avoids the explicit banned range |

Build.bat and RunUAT.bat exist. GenerateProjectFiles.bat is absent from Engine/Build/BatchFiles in this installed distribution. Direct target builds can use Build.bat. MinGW builds the original reference independently.

## Phase 3 verification

WorldSubsystem.h exposes UTickableWorldSubsystem. EnhancedInputComponent.h and InputMappingContext.h support action binding with a payload and MapKey. UnrealClient.h provides the filename overload of RequestScreenshot and the completion delegate. AutomationEditorCommon.cpp defines the Play-In-Editor start and end latent commands.

## Phase 4 rendering and inspection

UE 5.8.4 GameViewportClient.cpp derives wireframe from ViewModeIndex for each view family. SetViewMode selects the wireframe mode. HUD.h defaults DrawTexture to translucent blending. Scene-capture overlays require opaque blending to display the RGB channels independently of render-target alpha. CameraTypes.h exposes FMinimalViewInfo::PerspectiveNearClipPlane in centimetres. The Classic near plane starts at 5 cm and changes in 25 cm increments.

## Phase 5 motion and collision

UDataAsset and UDataAssetFactory in the installed engine support the generated DA_ArmConfig. UCapsuleComponent exposes the scaled radius and the scaled half-height excluding the hemispheres. The obstacle registry converts each registered primitive into Classic units using the same frame adapter as the robot. Capsule endpoints follow the component up vector, including actor rotation.

## Enhanced drops

In UE 5.8.4, ProceduralMeshComponent.h exposes AddCollisionConvexMesh and bUseComplexAsSimpleCollision. PrimitiveComponent.h exposes SetMassOverrideInKg, SetUseCCD and both physical velocity queries. A movable component can detach when simulation starts, so the part needs explicit reattachment after a settled drop.

## Teach 2.0, telemetry and replay (UE 5.8.4)

MaterialEditingLibrary.h exposes CreateMaterialExpression, ConnectMaterialProperty(FromExpression, OutputName, EMaterialProperty) and RecompileMaterial. EngineTypes.h defines BLEND_Translucent and MSM_Unlit, and SceneTypes.h defines MP_EmissiveColor and MP_Opacity. Python exposes them as unreal.BlendMode.BLEND_TRANSLUCENT, unreal.MaterialShadingModel.MSM_UNLIT and unreal.MaterialProperty.MP_EMISSIVE_COLOR / MP_OPACITY. FFileManagerGeneric::CreateFileWriterInternal calls MakeDirectory when the first OpenWrite fails, so FFileHelper::SaveStringToFile creates Saved/Telemetry on demand. In AutomationTest.h the SIZE_T overload of TestEqual covers uint64 on Win64, and TestNotEqual is a template. MSVC rejects comma-separated `static constexpr` members in a dllexport struct (C2487), so declare them one per line. `auto*` cannot be deduced from TObjectPtr elements in range-for, so spell out the pointer type.
The 5.8.4 LaunchEngineLoop.cpp parses -UseFixedTimeStep and -FPS= to set a fixed delta. The Chaos world smoke uses both at 60 Hz so the arm and physics scene advance together. The test records the settled body position before it assigns a bin.
UE 5.8.4 MaterialEditingLibrary.cpp sets a vector parameter and updates the material instance but returns its unmodified false local. The factory builder verifies the Tint value by reading it back. InstancedStaticMeshComponent.h supports bulk AddInstances with explicit local space and navigation flags.

## Phase 6 navigation and performance (UE 5.8.4)

NavigationData.h exposes `bForceRebuildOnLoad` as a config property. Setting it under [/Script/NavigationSystem.RecastNavMesh] makes Dynamic generation build a navmesh for maps saved without nav data. `UNavigationSystemV1::IsNavigationBeingBuilt` is false before the first build starts, so wait a minimum number of frames first. `ARecastNavMesh::GetNumActiveTiles` counts populated tiles. `FindPathToLocationSynchronously` and `UNavigationPath::IsValid/IsPartial` give the reachability check. Colliding presentation meshes carve dynamic navmesh, so use `SetCanEverAffectNavigation(false)` on figures. GameEngine.cpp clamps -ResX/-ResY to the desktop unless -ForceRes is passed. The `scalability` console command persists [ScalabilityGroups] into Saved/Config/WindowsEditor/GameUserSettings.ini. `r.MSAA.CompositingSampleCount` (default 4, ECVF_Scalability) sets the MSAA used to composite editor and debug primitives. `r.AntiAliasingMethod` is backed by URendererSettings, whose project-setting priority outranks scalability sections. `ProfileGPU` prints a per-pass GPU table to LogRHI, and `RHIGetGPUFrameCycles`, `GGameThreadTime` and `GRenderThreadTime` (RenderCore/RenderTimer.h) give per-frame timings.

## Phase 6 follow-up (2026-11-25)
- `UPrimitiveComponent::SetCanEverAffectNavigation(false)` must be called before `RegisterComponent()`. A ProceduralMeshComponent registered before its first mesh section has empty bounds, and FNavigationOctree::AddNode logs "Empty bounds, ignoring". Opting out first avoids the octree entry entirely.
- `/Engine/EngineMeshes/s_cube_1cm` is a 1 cm cube and `SM_MatPreviewMesh_01` has irregular bounds. Both are useful for testing bounds fitting (UPropSwapTable::Fit) without third-party content.
- `UStaticMesh::GetBoundingBox()` is in mesh-local space. `FBox::TransformBy(FTransform)` gives the instance's world AABB for comparisons.
- Engine Python is at `Engine/Binaries/ThirdParty/Python3/Win64/python.exe` (3.11). Tools/validate.ps1 uses it so the validators need no system Python.
