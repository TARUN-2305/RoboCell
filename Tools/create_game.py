"""Writes Tools/game_data.py into the Order No. 1 DataAssets (/Game/RoboCell/Data/Game). Run as a commandlet by
Tools/smoke.ps1. It does nothing when the source is unchanged (the SHA-256 is stored in DA_OrderNo1), so the binary
assets only change when the data does."""
import hashlib
import os
import sys

import unreal

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import game_data as G  # noqa: E402

FOLDER = "/Game/RoboCell/Data/Game"
assets = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

problems = G.check()
if problems:
    raise RuntimeError("game_data.py: " + "; ".join(problems))
with open(os.path.join(HERE, "game_data.py"), "rb") as f:
    digest = hashlib.sha256(f.read()).hexdigest()


def data(name, cls):
    path = f"{FOLDER}/{name}"
    obj = assets.load_asset(path) if assets.does_asset_exist(path) else None
    if obj is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", cls)
        obj = asset_tools.create_asset(name, FOLDER, cls, factory)
    if not obj:
        raise RuntimeError("Could not create " + path)
    return obj


def text(value):
    return unreal.Text(value or "")


def put(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


index = data("DA_OrderNo1", unreal.OrderNo1Data)
if (index.get_editor_property("source_hash") == digest and len(index.get_editor_property("beats")) == len(G.BEATS)
        and index.get_editor_property("claw")):
    unreal.log(f"ROBOCELL_GAME_DATA unchanged toys={len(G.TOYS)} tools={len(G.TOOLS)} days={len(G.DAYS)} beats={len(G.BEATS)} hash={digest[:12]}")
else:
    toys = [put(data(f"DA_Toy_{t['id']}", unreal.ToyDefinition), id=t["id"], display_name=text(t["name"]),
                half_width=t["half_width"], height=t["height"], mass_kg=t["mass_kg"], softness=t["softness"],
                centre_tolerance=t["centre_tolerance"], yaw_period=t["yaw_period"], yaw_tolerance=t["yaw_tolerance"],
                coins=t["coins"], from_day=t["from_day"], half_length=t["half_length"]) for t in G.TOYS]
    tools = [put(data(f"DA_Tool_{t['id']}", unreal.ToolDefinition), id=t["id"], display_name=text(t["name"]),
                 fit={k: float(v) for k, v in t["fit"].items()}, takes_pads=t["takes_pads"]) for t in G.TOOLS]
    e = G.ECONOMY
    upgrades = []
    for u in e["upgrades"]:
        row = unreal.UpgradeRow()
        put(row, id=u["id"], display_name=text(u["name"]), cost=u["cost"], from_day=u["from_day"])
        upgrades.append(row)
    economy = put(data("DA_Economy", unreal.EconomyAsset), pad_fit_bonus=e["pad_fit_bonus"],
                  secure_quality=e["secure_quality"], wobbly_quality=e["wobbly_quality"], transit_base=e["transit_base"],
                  transit_gain=e["transit_gain"], softness_transit_loss=e["softness_transit_loss"], upgrades=upgrades,
                  min_items=e["min_items"], max_items=e["max_items"], hopper_toys=e["hopper_toys"],
                  electricity_per_unit=e["electricity_per_unit"], electricity_share=e["electricity_share"],
                  shops=[text(s) for s in e["shops"]], day_real_minutes=e["day_real_minutes"], wake_hour=e["wake_hour"],
                  shift_start_hour=e["shift_start_hour"], shift_end_hour=e["shift_end_hour"],
                  sunrise_hour=e["sunrise_hour"], sunset_hour=e["sunset_hour"], lorry_hour=e["lorry_hour"],
                  lorry_wait_minutes=e["lorry_wait_minutes"])
    c, p = G.CLAW, G.PENDANT
    claw = put(data("DA_Claw", unreal.ClawAsset), speed=c["speed"], gentle_speed=c["gentle_speed"], accel=c["accel"],
               gentle_accel=c["gentle_accel"], roll_speed=c["roll_speed"], min_reach=c["min_reach"],
               max_reach=c["max_reach"], min_height=c["min_height"], max_height=c["max_height"],
               carry_height=c["carry_height"], capture_radius=c["capture_radius"], pendant_from_day=p["from_day"],
               pendant_loops_from_day=p["loops_from_day"], pendant_max_points=p["max_points"],
               pendant_settle_seconds=p["settle_seconds"], suggested_keeper_name=text(G.NAMES["keeper"]),
               suggested_arm_name=text(G.NAMES["arm"]))
    days = [put(data(f"DA_Day_{d['day']:02d}", unreal.DayDefinition), day=d["day"], act=d["act"], orders=d["orders"],
                ritual_seconds=d["ritual_seconds"], title=text(d["title"])) for d in G.DAYS]
    when = {"DayStart": unreal.BeatWhen.DAY_START, "FirstCoin": unreal.BeatWhen.FIRST_COIN,
            "OrderPacked": unreal.BeatWhen.ORDER_PACKED, "DayEnd": unreal.BeatWhen.DAY_END}
    kind = {"Card": unreal.BeatKind.CARD, "Note": unreal.BeatKind.NOTE, "Page": unreal.BeatKind.PAGE}
    beats = [put(data(f"DA_Beat_{b['id']}", unreal.StoryBeatAsset), id=b["id"], day=b["day"], when=when[b["when"]],
                 count=b.get("count", 0), kind=kind[b["kind"]], world=b.get("world") or "None",
                 title=text(b.get("title")), body=text(b["body"]), signature=text(b.get("signature")))
             for b in G.BEATS]
    put(index, toys=toys, tools=tools, economy=economy, claw=claw, days=days, beats=beats, source_hash=digest)
    # Rows removed from game_data.py are deleted so the folder matches the source.
    keep = {f"DA_Toy_{t['id']}" for t in G.TOYS} | {f"DA_Tool_{t['id']}" for t in G.TOOLS} | \
           {f"DA_Day_{d['day']:02d}" for d in G.DAYS} | {f"DA_Beat_{b['id']}" for b in G.BEATS} | {"DA_Economy", "DA_Claw", "DA_OrderNo1"}
    for path in assets.list_assets(FOLDER, recursive=False):
        name = path.rsplit("/", 1)[-1].split(".")[0]
        if name not in keep and not assets.delete_asset(path):
            raise RuntimeError("Could not delete stale " + path)
    if not assets.save_directory(FOLDER, only_if_is_dirty=False, recursive=False):
        raise RuntimeError("Could not save " + FOLDER)
    unreal.log(f"ROBOCELL_GAME_DATA written toys={len(toys)} tools={len(tools)} days={len(days)} beats={len(beats)} hash={digest[:12]}")
