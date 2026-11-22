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
unreal.log("ROBOCELL_TEST_CELL_OPEN")
