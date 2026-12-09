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

## Phase 7 lighting (UE 5.8.4, 2026-11-25)
- `SpawnActor` composes the spawn transform with the CDO root component's relative transform (`AActor::PostSpawnInitialize`). `ASpotLight`'s root already has a -90 pitch, so spawning it with `FRotator(-90,0,0)` aimed it straight up. Spawn lights unrotated, then aim them.
- A light component must be `Movable` before it can be moved or turned at runtime. `ASpotLight` constructs its component `Stationary`; `SetActorRotation` on it is silently refused, so call `SetMobility(Movable)` first. (`USceneComponent::SetMobility` reregisters the component.)
- Two movable directional lights with equal `ForwardShadingPriority` print an on-screen warning in non-shipping builds ("Multiple directional lights are competing..."). `UDirectionalLightComponent::SetForwardShadingPriority` settles it at runtime.
- `UTextRenderComponent::SetTextRenderColor` takes an `FColor`, but the default text material uses it as linear. Dark ink like `FColor(40,40,46)` reads as mid grey once lit; pass `FLinearColor(sRGB).ToFColor(false)`.
- With `r.DefaultFeature.AutoExposure=False` the exposure is fixed: about 4 lux on a surface reads as its albedo colour (the Day theme's sun). A practical light at 91 cd 2 m above the bench gave about 23 lux, which burnt the colours out.

## Play-test 5: the keeper (UE 5.8.4, 2026-11-26)
- `FParse::Value(Cmd,Key,FString&)` stops at the first comma unless `bShouldStopOnSeparator=false` is passed. `-Walk=-760,-820,38` parsed as `-760` until that flag was set.
- An orthographic camera with automatic near/far planes (`SetAutoCalculateOrthoPlanes(true)`, the default) fits the planes to the whole scene, so anything above the subject (the crane bridge) draws over it. `SetAutoCalculateOrthoPlanes(false)` with explicit `SetOrthoNearClipPlane`/`SetOrthoFarClipPlane` and the eye below the obstruction fixes it.
- The arm's collision registry (`RoboCellSimSubsystem`) takes every colliding primitive on actors tagged `RoboCell.Obstacle` as a box from its component bounds, so collision for the walking keeper cannot live on the environment actors: the instanced props' bounds span the whole hall. The keeper's solids are hidden `BlockAll` instanced copies on a separate untagged actor, with `SetCanEverAffectNavigation(false)` so the navmesh and the factory check are unchanged.
- The template's `ABP_Unarmed` (UE 5.8 Third Person template) only casts its owner to `ACharacter` and reads the movement component's velocity and `IsFalling`, so it drives any C++ `ACharacter`. The `CR_Mannequin_FootIK` control rig needs the ControlRig plugin, which is enabled by default. `MM_WallJump` references an asset outside the Mannequins folder and fails to load, so Tools/characters.ps1 leaves it out.
- `UInputComponent`-free mouse look: `APlayerController::GetInputMouseDelta` returns about 0.07 per pixel of travel, so 3 degrees per unit feels right.
- Crisp HUD text: `FCanvasTextItem` with an `FSlateFontInfo` built from `/Engine/EngineFonts/Roboto.Roboto` at the pixel size it is drawn (instead of scaling `GEngine->GetSmallFont()`), measured with `FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure`. Needs the Slate and SlateCore modules.
- World-space UI without a widget asset: `UWidgetComponent::SetSlateWidget` takes any Slate widget built in C++ (`SBorder`, `SVerticalBox`, `STextBlock` with `FCoreStyle::GetDefaultFontStyle`). With `EWidgetSpace::World`, `SetDrawSize` in pixels and a world scale of centimetres per pixel, it is a crisp screen in the world (the controls desk). Needs the UMG module. It also runs under `-NullRHI` (the keeper smoke check).
- `UCharacterMovementComponent` consumes `AddMovementInput` in its own tick, after the possessing controller's `PlayerTick`, so a headless check can push the character from the controller tick and read where it ended up.

## Play-test 5, stage 2: the clock and the sky (UE 5.8.4, 2026-11-26)
- A second atmosphere light: `UDirectionalLightComponent::SetAtmosphereSunLight(true)` plus `SetAtmosphereSunLightIndex(1)` makes the moon the sky atmosphere's second light, so the sky follows the sun by day and stays dark under the moon at night.
- Two movable directional lights can both stay registered if only one casts shadows and the other has a lower `ForwardShadingPriority`; the sky swaps both when daylight passes one half.
- Relighting every frame is wasteful: the sky only reapplies its lights when the shown hour moves by 0.01 (about every half second of play at 1.2 clock minutes a second).
- A rotating mover (`ARoboCellEnvironment::HoldMotion` with a turn) is enough for clock hands: a hand drawn along +z in its pivot's frame turns clockwise as seen from -y with a positive pitch.
- `UCharacterMovementComponent` carried the keeper (capsule 38/96) up onto a 34 cm cot frame and across the mattress even with `MaxStepHeight` 30: a low edge inside the capsule's lower hemisphere is climbable whatever the step height. A tall invisible blocker (a hidden `StaticMeshActor` cube in SL_Gameplay, like the boundary walls) gives the capsule a vertical face, and it stops. Tall props (the bench, the desk) never needed one.

## Play-test 5, stage 3: the lorry and the belts (UE 5.8.4, 2026-11-26)
- A mover can follow any path if the hold carries an offset as well as a phase: `ARoboCellEnvironment::HoldMotion(name, phase, visible, turn, offset)`. The lorry's parts are authored local to its centre (the motion's pivot), so the turn turns it about its own middle.
- Collision copies for the keeper can sit on a mover (the lorry, the gate, the dock door's panels) and are moved with it; `SetRelativeLocation` teleports them, so a keeper standing in the way is pushed out rather than swept.
- `FParse::Value` reads `-ClockTo=19.05` as a float; a shot can run the sim on with `URoboCellSimSubsystem::Advance` before the first frame so Core's state (the mail in) matches what is shown.

## Play-test 5, stage 4: the arm lines and the countryside (UE 5.8.4, 2026-11-26)
- `/Engine/BasicShapes/Cone` is centred like the other basic shapes (100 cm tall, 100 cm across its base), so stacked cones read as a fir only if the upper one starts where the lower one is as wide as the upper one's base; higher up its base shows as a brim.
- A rotated cube half sunk into a box makes a gable roof: rotate 45 degrees about the ridge's axis and size it (w+overhang)/sqrt(2).
- Runtime arms can be posed with plain `UStaticMeshComponent`s placed in world space each tick (a link is a cube between two joints, `(To-From).Rotation()`); kit material instances load with `LoadObject<UMaterialInterface>("/Game/RoboCell/Environment/Materials/MI_x.MI_x")`.
- In the workshop smoke run the pilot plays eight fixed steps a frame, so night 1's shift lasts a few real seconds: presentation timers in real time (a line unfolding over 2 s) may never finish there. The check tests the line's state, not its running.

## Save and load (UE 5.8.4, 2026-11-27)
- UBT's adaptive unity build compiles files that git reports as modified on their own and pastes the rest into unity blobs. After a commit, every file went back into blobs and file-local names in anonymous namespaces (`Cube`, `Turn`, `InY`) clashed, even with an engine header's parameter (CanvasItem.h's `InY`, error C4459). `bUseUnity = false` in a module's Build.cs ends it.
- `FJsonObject::Values` in UE 5.8 does not iterate as a plain `TMap<FString,...>` pair with structured bindings into `FString`; reading known keys with `TryGetNumberField` is simpler.
- Floats written with `%.9g` read back bit for bit through `FJsonSerializer` (a double), so a save written, loaded and written again is the same text.

## Teach pendant and names (UE 5.8.4, 2026-12-09)
- `APlayerController::InputKey(const FInputKeyParams&)` is deprecated and `final` in 5.8; override `InputKey(const FInputKeyEventArgs&)` (fields `Key`, `Event`) to take raw keys before Enhanced Input. Returning true without calling `Super` keeps the key from the input stack, which is how a naming card types without moving the keeper.
- `FParse::Value(Cmd, TEXT("Names="), Out)` stops at a comma by default; pass `bShouldStopOnSeparator=false` for `-Names=Robin,Moth`.
- `AHUD::DrawLine` takes screen pixels; this HUD's `Box`/`Write` take pixels divided by its `Ui` scale, so projected points are used as they are for lines and divided by `Ui` for labels.
