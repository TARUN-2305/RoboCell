import unreal

path = "/Game/RoboCell/Maps/L_TestCell"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(path):
    if not levels.load_level(path):
        raise RuntimeError(f"Could not open {path}")
elif not levels.new_level(path):
    raise RuntimeError(f"Could not create {path}")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if world.get_outermost().get_name() != path:
    raise RuntimeError(f"Unexpected editor world: {world.get_path_name()}")
config_dir = "/Game/RoboCell/Data"
config_name = "DA_ArmConfig"
config_path = f"{config_dir}/{config_name}"
if not unreal.EditorAssetLibrary.does_asset_exist(config_path):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.ArmConfigAsset)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        config_name, config_dir, unreal.ArmConfigAsset, factory
    )
    if not asset or not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not create {config_path}")
spark_path = "/Game/RoboCell/VFX/NS_ContactBurst"
if not unreal.EditorAssetLibrary.does_asset_exist(spark_path):
    source = "/Niagara/DefaultAssets/Templates/Systems/RadialBurst"
    template = unreal.load_object(None, f"{source}.RadialBurst")
    if not template or not unreal.EditorAssetLibrary.duplicate_loaded_asset(template, spark_path):
        raise RuntimeError(f"Could not generate {spark_path} from {source}")
    if not unreal.EditorAssetLibrary.save_asset(spark_path):
        raise RuntimeError(f"Could not save {spark_path}")
unreal.log("ROBOCELL_TEST_CELL_OPEN")
