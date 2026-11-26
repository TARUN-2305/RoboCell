"""Build the factory kit and split the campus into reproducible, always-loaded levels."""
from pathlib import Path
import json
import os
import sys
import unreal

sys.path.insert(0, str(Path(__file__).parent))
from factory_layout import CAMERAS, COLORS, MOTIONS, recipe
import factory_layout

ROOT = "/Game/RoboCell"
DATA = ROOT + "/Data/Environment"
MAT = ROOT + "/Environment/Materials"
MAP = ROOT + "/Maps"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
worlds = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
edit = unreal.MaterialEditingLibrary


def save(obj):
    if not assets.save_loaded_asset(obj, False):
        raise RuntimeError("Could not save " + obj.get_path_name())
    return obj


def asset(name, folder, kind, factory):
    path = f"{folder}/{name}"
    obj = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, folder, kind, factory)
    if not obj:
        raise RuntimeError("Could not create " + path)
    return obj


def data(name, cls):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", cls)
    return asset(name, DATA, cls, factory)


def linear(rgb):
    def component(n):
        return ((n/255 + .055)/1.055)**2.4 if n>10 else n/3294.6
    return unreal.LinearColor(*(component(v) for v in rgb),1)


def transform(pos, rotation=(0,0,0), size=(100,100,100)):
    pitch,yaw,roll = rotation
    return unreal.Transform(location=unreal.Vector(*pos), rotation=unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw),
                            scale=unreal.Vector(*(v/100 for v in size)))


def master(name, roughness, metal=0, emissive=False, glass=False):
    if assets.does_asset_exist(f"{MAT}/{name}"):
        existing=assets.load_asset(f"{MAT}/{name}")
        if not existing.get_editor_property("used_with_instanced_static_meshes"):
            existing.set_editor_property("used_with_instanced_static_meshes",True)
            edit.recompile_material(existing)
        return save(existing)
    m = asset(name, MAT, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes",True)
    if glass:
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("two_sided",True)
    if emissive or glass:
        m.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
    def parameter(cls, label, value, prop, y):
        node = edit.create_material_expression(m,cls,-280,y)
        node.set_editor_property("parameter_name",label)
        node.set_editor_property("default_value",value)
        if not edit.connect_material_property(node,"",prop):
            raise RuntimeError(f"Material connection failed for {name}.{label}")
    mp=unreal.MaterialProperty
    parameter(unreal.MaterialExpressionVectorParameter,"Tint",linear((200,200,200)),
              mp.MP_EMISSIVE_COLOR if emissive or glass else mp.MP_BASE_COLOR,0)
    if glass:
        parameter(unreal.MaterialExpressionScalarParameter,"Opacity",.22,mp.MP_OPACITY,140)
    elif not emissive:
        parameter(unreal.MaterialExpressionScalarParameter,"Roughness",roughness,mp.MP_ROUGHNESS,150)
        parameter(unreal.MaterialExpressionScalarParameter,"Metallic",metal,mp.MP_METALLIC,280)
    edit.recompile_material(m)
    return save(m)


def make_materials():
    families={
        "M_Concrete":master("M_Concrete",.89),"M_PaintedMetal":master("M_PaintedMetal",.42,.34),
        "M_Rubber":master("M_Rubber",.96),"M_Glass":master("M_Glass",0,glass=True),
        "M_EmissiveStrip":master("M_EmissiveStrip",0,emissive=True),"M_Cardboard":master("M_Cardboard",.95),
        "M_Screen":master("M_Screen",0,emissive=True)}
    groups={"concrete":"M_Concrete","seam":"M_Concrete","rubber":"M_Rubber","glass":"M_Glass","pane":"M_Glass",
            "lamp":"M_EmissiveStrip","screen":"M_Screen","wood":"M_Cardboard","carton":"M_Cardboard","kraft":"M_Cardboard",
            "go":"M_EmissiveStrip","caution":"M_EmissiveStrip","display":"M_Screen","window":"M_EmissiveStrip",
            **{k:"M_Concrete" for k in ("meadow","meadow_dark","field","crop","foliage","pine","bark","hill","range","brick","tile")}}
    result={}
    for name,rgb in COLORS.items():
        inst=asset("MI_"+name,MAT,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(inst,families[groups.get(name,"M_PaintedMetal")])
        tint=linear(rgb)
        edit.set_material_instance_vector_parameter_value(inst,"Tint",tint)
        actual=edit.get_material_instance_vector_parameter_value(inst,"Tint")
        if max(abs(getattr(actual,c)-getattr(tint,c)) for c in ("r","g","b"))>.001:
            raise RuntimeError("Tint readback failed for "+name)
        # Unlit glass adds its tint to what is behind it: dark see-through panes, brighter skylights.
        if name in ("glass","pane"):
            edit.set_material_instance_scalar_parameter_value(inst,"Opacity",.09)
            if abs(edit.get_material_instance_scalar_parameter_value(inst,"Opacity")-.09)>.001:
                raise RuntimeError("Opacity readback failed for glass")
        result[name]=save(inst)
    return result


def open_map(name):
    path=MAP+"/"+name
    ok=levels.load_level(path) if assets.does_asset_exist(path) else levels.new_level(path)
    if not ok: raise RuntimeError("Could not open "+path)


def actor(cls,label,where=(0,0,0)):
    for old in actors.get_all_level_actors():
        if old.get_actor_label()==label and old.get_class()==cls.static_class():
            return old
    obj=actors.spawn_actor_from_class(cls,unreal.Vector(*where))
    if not obj: raise RuntimeError(label)
    obj.set_actor_label(label)
    return obj


def section(name,layout):
    open_map(name)
    obj=actor(unreal.RoboCellEnvironment,name)
    obj.set_editor_property("layout",layout)
    if not levels.save_current_level(): raise RuntimeError(name)


materials=make_materials()
batches, signs, obstacles=recipe()
swaps=data("DA_PropSwaps",unreal.PropSwapTable)
# Tier B (docs/ASSET_SHOPPING_LIST.md): prop id -> imported mesh path, or null to hide a kit batch.
swap_file=os.path.join(unreal.Paths.project_content_dir(),"RoboCell/ThirdParty/PropSwaps.json")
mapped,hidden={},[]
if os.path.exists(swap_file):
    with open(swap_file,encoding="utf-8") as f:
        for prop,path in json.load(f).items():
            if path is None: hidden.append(prop); continue
            mesh=assets.load_asset(path)
            if isinstance(mesh,unreal.StaticMesh): mapped[prop]=mesh
            else: unreal.log_warning(f"Prop swap {prop}: {path} is not a static mesh, keeping the kit mesh")
swaps.set_editor_property("meshes",mapped)
swaps.set_editor_property("hidden",hidden)
unreal.log(f"ROBOCELL_PROP_SWAPS mapped={len(mapped)} hidden={len(hidden)}")
swaps=save(swaps)
themes={}
# name, sun pitch, sun lux, fog density, sun colour, fill lux, fill colour, practical scale
for name,pitch,intensity,fog,rgb,fill,fill_rgb,practical in [
    ("Day",-44,4.5,.006,(250,238,209),1.4,(194,219,255),1.0),
    ("Night",-38,.12,.012,(150,170,222),.18,(96,118,170),2.4),
    ("Rain",-29,1.85,.042,(167,188,201),.9,(170,190,210),1.3)]:
    theme=data("DA_Theme_"+name,unreal.EnvironmentThemeAsset)
    for k,v in dict(sun_pitch=pitch,sun_intensity=intensity,sun_color=linear(rgb),fog_density=fog,rain=name=="Rain",
                    fill_intensity=fill,fill_color=linear(fill_rgb),practical_scale=practical).items():
        theme.set_editor_property(k,v)
    # Fog adds its colour over distance whatever the light, so at night the default pale blue read as a glowing sky
    # (play-test 5, Game_Dock). The night's fog is a dark navy; Day and Rain keep the default.
    if name=="Night": theme.set_editor_property("fog_color",unreal.LinearColor(.022,.03,.05,1))
    themes[name]=save(theme)
views={}
for name,(eye,target) in CAMERAS.items():
    v=unreal.FactoryView()
    v.set_editor_property("eye",unreal.Vector(*eye)); v.set_editor_property("target",unreal.Vector(*target))
    views[name]=v
layouts={group:data("DA_Factory_"+group,unreal.EnvironmentLayoutAsset) for group in ("Campus","Hall","Cell","Exterior")}
rows={group:[] for group in layouts}
for (prop,mat,mesh,motion),poses in batches.items():
    group="Exterior" if motion in ("Truck","Gate") or prop in ("yard","verge","road","road_line","skyline","light_mast","yard_light","grounds","boundary_post","boundary_rail","gate_post","door_step","lamp_post","lamp_head","lamp_glow") or prop.startswith("out_") else "Cell" if prop.startswith(("cell_","fence_","weld_","station_","robot_","joint_")) else "Hall"
    row=unreal.FactoryBatch()
    for key,val in dict(prop_id=prop,material=materials[mat],mesh=assets.load_asset("/Engine/BasicShapes/"+mesh),
                        motion=motion or "None",instances=[transform(pos,rot,size) for pos,size,rot in poses]).items():
        row.set_editor_property(key,val)
    rows[group].append(row)
labels=[]
for caption,pos,yaw,height in signs:
    s=unreal.FactorySign()
    s.set_editor_property("caption",caption); s.set_editor_property("pose",transform(pos,(0,yaw,0)))
    s.set_editor_property("letter_height",height); labels.append(s)
for group,layout in layouts.items():
    layout.set_editor_property("batches",rows[group])
    layout.set_editor_property("swaps",swaps)
    layout.set_editor_property("themes",themes)
    movements={}
    for key,(pivot,travel,freq,rate) in MOTIONS.items():
        m=unreal.FactoryMotion()
        for attr,val in dict(pivot=unreal.Vector(*pivot),travel=unreal.Vector(*travel),frequency=freq,yaw_rate=rate).items():
            m.set_editor_property(attr,val)
        movements[key]=m
    layout.set_editor_property("motions",movements)
    if group=="Campus":
        layout.set_editor_property("signs",labels);layout.set_editor_property("cameras",views)
        layout.set_editor_property("themes",themes)
        boxes=[]
        for lo,hi in obstacles:
            box=unreal.Box()
            box.set_editor_property("min",unreal.Vector(*lo));box.set_editor_property("max",unreal.Vector(*hi))
            boxes.append(box)
        layout.set_editor_property("obstacles",boxes)
    save(layout)
for group in ("Hall","Cell","Exterior"): section("SL_"+group,layouts[group])
open_map("SL_Lighting")
actor(unreal.SkyAtmosphere,"Campus atmosphere")
for i,(x,y,z) in enumerate(((0,-120,290),(-950,600,350),(1150,-580,390),(1630,120,375))):
    light=actor(unreal.PointLight,"Practical "+str(i),(x,y,z))
    comp=light.get_component_by_class(unreal.PointLightComponent)
    comp.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    comp.set_editor_property("intensity_units",unreal.LightUnits.CANDELAS)
    comp.set_editor_property("intensity",38)
    comp.set_editor_property("attenuation_radius",1050)
    comp.set_editor_property("cast_shadows",False)
for i,(x,y,z,candelas,radius) in enumerate(factory_layout.site_lights()):
    light=actor(unreal.PointLight,"Site lamp "+str(i),(x,y,z))
    light.set_actor_location(unreal.Vector(x,y,z),False,False)   # actor() reuses a lamp by label; move it too
    comp=light.get_component_by_class(unreal.PointLightComponent)
    comp.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE)
    comp.set_editor_property("intensity_units",unreal.LightUnits.CANDELAS)
    comp.set_editor_property("intensity",candelas)
    comp.set_editor_property("attenuation_radius",radius)
    comp.set_editor_property("light_color",unreal.Color(r=255,g=214,b=160,a=255))
    comp.set_editor_property("cast_shadows",False)
if not levels.save_current_level(): raise RuntimeError("SL_Lighting")
open_map("SL_Gameplay")
actor(unreal.PlayerStart,"Cell entrance",(-500,-320,0))
cube=assets.load_asset("/Engine/BasicShapes/Cube")
def collision_box(label,pos,size,rotation=(0,0,0)):
    obj=actor(unreal.StaticMeshActor,label,pos)
    obj.set_actor_transform(transform(pos,rotation,size),False,True)
    obj.set_actor_hidden_in_game(True)
    obj.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(cube)
collision_box("Hall walkable floor",(0,0,-135),(4000,2800,20))
collision_box("Office upper floor",(-1000,1020,156),(700,490,20))
collision_box("Office ramp",(-1582,815,13),(548,150,12),(31.6,0,0))
# The site boundary (play-test 5): invisible walls along the fence. The lorry is a mover without collision, so it alone
# drives through the east gate.
west,east,north=factory_layout.SITE
for label,pos,size in [("Boundary south",((west+east)/2,-north,175),(east-west+80,40,600)),
                       ("Boundary north",((west+east)/2,north,175),(east-west+80,40,600)),
                       ("Boundary west",(west,0,175),(40,2*north+80,600)),
                       ("Boundary east and gate",(east,0,175),(40,2*north+80,600))]:
    collision_box(label,pos,size)
# The keeper's cot (play-test 5, stage 2): a walking capsule rides up over a low edge like the cot's 34 cm frame, so an
# invisible blocker stands round it.
cot_x,cot_y=factory_layout.COT
collision_box("Cot blocker",(cot_x,cot_y,factory_layout.FLOOR+60),(84,199,120))
for i,(lo,hi) in enumerate(obstacles):
    collision_box("Factory obstacle "+str(i),tuple((a+b)/2 for a,b in zip(lo,hi)),tuple(b-a for a,b in zip(lo,hi)))
if not levels.save_current_level(): raise RuntimeError("SL_Gameplay")
section("L_Factory_Persistent",layouts["Campus"])
world=worlds.get_editor_world()
volume=actor(unreal.NavMeshBoundsVolume,"Factory walkways",(0,0,118))
_,extent=volume.get_actor_bounds(False)
scale=volume.get_actor_scale3d()
if min(extent.x,extent.y,extent.z)<=0:
    raise RuntimeError("Factory navigation volume needs a brush")
volume.set_actor_scale3d(unreal.Vector(2050*scale.x/extent.x,1450*scale.y/extent.y,320*scale.z/extent.z))
for name in ("Lighting","Hall","Cell","Exterior","Gameplay"):
    path=MAP+"/SL_"+name
    if not unreal.GameplayStatics.get_streaming_level(world,path):
        if not unreal.EditorLevelUtils.add_level_to_world(world,path,unreal.LevelStreamingAlwaysLoaded):
            raise RuntimeError("Could not stream "+path)
if not unreal.EditorLoadingAndSavingUtils.save_map(world,MAP+"/L_Factory_Persistent"):
    raise RuntimeError("Could not save persistent streaming references")
open_map("L_TestCell")
open_map("L_Factory_Persistent")
world=worlds.get_editor_world()
for name in ("Lighting","Hall","Cell","Exterior","Gameplay"):
    if not unreal.GameplayStatics.get_streaming_level(world,MAP+"/SL_"+name):
        raise RuntimeError("Missing saved streaming reference: "+name)
unreal.log(f"ROBOCELL_FACTORY_BUILT batches={len(batches)} instances={sum(map(len,batches.values()))} marks={len(views)}")
