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
