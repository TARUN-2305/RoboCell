"""Order No. 1 game data (docs/12): the one authoring source for toys, tools, the economy, days and story beats.

Tools/create_game.py writes it into DataAssets under /Game/RoboCell/Data/Game (DA_OrderNo1 and the rows it lists).
Core's defaultGameData() mirrors these numbers for headless tests, and RoboCell.Sim.GameData fails if the two
drift apart, so change both together, then run Tools/smoke.ps1 (or Tools/ci_local.ps1).
Text is in English; every string becomes an FText in the assets (localisation-ready, docs/12 §13.5).
"""

# In ToyKind order (Core): block, ball, duck, bear. Sizes are Core units (1 = 50 cm). half_width is along the grasp
# axis (the jaws close on it); half_length is across it. Together with height they are the toy's solid footprint.
TOYS = [
    dict(id="block", name="Wooden block", half_width=.15, height=.30, mass_kg=.20, softness=.0,
         centre_tolerance=.14, yaw_period=90, yaw_tolerance=50, coins=1, from_day=1, half_length=.15),
    dict(id="ball", name="Ball", half_width=.16, height=.32, mass_kg=.15, softness=.1,
         centre_tolerance=.12, yaw_period=0, yaw_tolerance=0, coins=2, from_day=2, half_length=.16),
    dict(id="duck", name="Rubber duck", half_width=.12, height=.30, mass_kg=.10, softness=.3,
         centre_tolerance=.11, yaw_period=180, yaw_tolerance=45, coins=2, from_day=4, half_length=.22),
    dict(id="bear", name="Plush bear", half_width=.15, height=.42, mass_kg=.12, softness=.8,
         centre_tolerance=.12, yaw_period=180, yaw_tolerance=70, coins=3, from_day=10, half_length=.14),
]

# In ToolKind order (Core): old jaws, V-jaws, soft fingers. Fit is 0..1 per toy id.
TOOLS = [
    dict(id="jaws", name="Old jaws", fit=dict(block=.95, ball=.58, duck=.75, bear=.55), takes_pads=True),
    dict(id="vjaws", name="V-jaws", fit=dict(block=.60, ball=.95, duck=.55, bear=.35), takes_pads=True),
    dict(id="soft", name="Soft fingers", fit=dict(block=.70, ball=.60, duck=.95, bear=.95), takes_pads=False),
]

ECONOMY = dict(
    pad_fit_bonus=.1, secure_quality=.7, wobbly_quality=.42,
    transit_base=4, transit_gain=26, softness_transit_loss=.4,
    # In Upgrade order (Core): rubber pads, V-jaws.
    upgrades=[dict(id="pads", name="Rubber pads", cost=8, from_day=1),
              dict(id="vjaws", name="V-jaws", cost=20, from_day=2)],
    min_items=2, max_items=4, hopper_toys=10,
    electricity_per_unit=.02, electricity_share=.2,
    shops=["Pip's Toys, Harbour Street", "The Rocking Horse", "Little Lantern Toys", "Button & Bow", "Kite Street Toys"],
    # The 24-hour clock (play-test 5, docs/12 §23): a whole day in 20 real minutes. Hours of the day: the keeper wakes
    # at 18:30, the shift runs 20:00-04:00 (it ends on time, packed or not), the sun is up 06:00-18:00.
    day_real_minutes=20, wake_hour=18.5, shift_start_hour=20, shift_end_hour=4, sunrise_hour=6, sunset_hour=18,
    # The lorry (play-test 5, stage 3): at the dock at 19:00 with the night's mail, gone with the packed boxes 20
    # minutes later. It must come between waking and the shift, so the orders are in before the work starts.
    lorry_hour=19, lorry_wait_minutes=20,
)

# The claw's feel (docs/12 §7; Gate 07 moved it out of Core): speeds in units/s (1 unit = 50 cm), accelerations in
# units/s^2, the jaw turn in degrees/s, reach and heights in units from the arm's base. "gentle" is Shift.
CLAW = dict(speed=2.6, gentle_speed=1.1, accel=14, gentle_accel=4.5, roll_speed=90,
            min_reach=.9, max_reach=3.55, min_height=.12, max_height=2.2, carry_height=1.0, capture_radius=.3)

# The teach pendant (docs/12 §8, §12): in the desk drawer from night 3 (note_pendant says so), loops and speed from
# night 4 (note_loops). settle_seconds is the pause at a waypoint where the jaws open or close.
PENDANT = dict(from_day=3, loops_from_day=4, max_points=12, settle_seconds=.4)

# Names the keeper may keep or change (docs/12 §21): the badge on night 1, the arm on night 3. M. called the arm Moth.
NAMES = dict(keeper="Keeper", arm="Moth")

DAYS = [
    dict(day=1, act=1, orders=5, ritual_seconds=9, title="Night 1"),
    dict(day=2, act=1, orders=6, ritual_seconds=9, title="Night 2"),
    dict(day=3, act=1, orders=7, ritual_seconds=9, title="Night 3"),
]

# Story beats in firing order (docs/12 §13). when: DayStart, FirstCoin, OrderPacked (count = orders packed that day),
# DayEnd. kind: Card (read on arrival), Note (pinned on the board, from "M."), Page (the founder's notebook).
# Order No. 1 itself is never a beat: the letter is simply always on the board (docs/12 §13.1).
BEATS = [
    dict(id="listing", day=1, when="DayStart", kind="Card", title="NIGHT KEEPER WANTED",
         body="Meridian Works, Cell A.\nOne arm, one hopper, orders by the evening lorry.\nNo experience needed. Must like quiet.\nKeys are under the lamp.",
         signature="M."),
    dict(id="note_lamp", day=1, when="DayStart", kind="Note",
         body="The lamp switch sticks.\nHit it twice.", signature="M."),
    # The hall's arm lines wake one a night (play-test 5, stage 4; docs/12 §14): the world change names the line.
    dict(id="note_first_coin", day=0, when="FirstCoin", kind="Note", world="line_east",
         body="Your first box. Good.\nThe belt takes it to the dock.\nListen: the east line\nhas woken up to keep you company.", signature="M."),
    dict(id="page_grips", day=1, when="DayEnd", kind="Page", title="On grips",
         body="A hand is only as good as where it closes.\nOver the middle, square to the faces,\nand even an old jaw holds.\nWhen a toy slips, it tells you why.\nListen to it."),
    dict(id="note_balls", day=2, when="DayStart", kind="Note",
         body="Balls tonight.\nFlat jaws hate round things.\nThere is a V-jaw on the bench.", signature="M."),
    dict(id="note_west_line", day=2, when="OrderPacked", count=1, kind="Note", world="line_west",
         body="The west line made balls\nfor thirty years.\nIt starts when it hears the arm.", signature="M."),
    dict(id="note_tea", day=2, when="OrderPacked", count=3, kind="Note",
         body="Halfway. There is tea\nin the break room.\nNobody has drunk it in years.", signature="M."),
    dict(id="page_round", day=2, when="DayEnd", kind="Page", title="On round things",
         body="A ball touches a flat jaw at one point a side.\nCut the jaw into a V and it touches at two.\nMore contact, less roll.\nThat is the whole trick, and half of robotics."),
    dict(id="note_truck", day=3, when="DayStart", kind="Note",
         body="The driver has kept this road\nfor twenty years.\nWave. They always wave back.", signature="M."),
    # The teach pendant (docs/12 §8): the world change puts it on the desk; reading the note asks the arm's name.
    dict(id="note_pendant", day=3, when="DayStart", kind="Note", world="pendant",
         body="The teach pendant is in the desk drawer.\nShow the arm a move once\nand it will do it again.\nI called the arm Moth.\nIt always worked under the lamp.", signature="M."),
    dict(id="note_stacker", day=3, when="OrderPacked", count=1, kind="Note", world="line_south",
         body="The stacker in the south bay\nwas the last thing I fixed.\nIt is slow. So was I.", signature="M."),
    dict(id="page_rhythm", day=3, when="DayEnd", kind="Page", title="On rhythm",
         body="The driver keeps the same route every night,\nthe same turns at the same pace.\nA good program is the same:\nthe same moves in the same order,\nuntil it can run without you."),
    dict(id="note_loops", day=4, when="DayStart", kind="Note",
         body="The pendant can count now.\nTell it how many times,\nand how fast.\nA wobbly toy likes it slow.", signature="M."),
]


def check():
    """Static checks that need no engine (run by create_game.py before writing anything)."""
    problems = []
    if [t["id"] for t in TOYS] != ["block", "ball", "duck", "bear"]:
        problems.append("TOYS must be block, ball, duck, bear (Core ToyKind order)")
    for toy in TOYS:
        if not 0 < toy["half_length"] <= .3:
            problems.append(f"{toy['id']}: half_length must be in (0, .3]")
    if [t["id"] for t in TOOLS] != ["jaws", "vjaws", "soft"]:
        problems.append("TOOLS must be jaws, vjaws, soft (Core ToolKind order)")
    for tool in TOOLS:
        for toy in TOYS:
            fit = tool["fit"].get(toy["id"])
            if fit is None or not 0 <= fit <= 1:
                problems.append(f"{tool['id']} needs a 0..1 fit for {toy['id']}")
    if [u["id"] for u in ECONOMY["upgrades"]] != ["pads", "vjaws"]:
        problems.append("upgrades must be pads, vjaws (Core Upgrade order)")
    e = ECONOMY
    since = lambda h: (h - e["wake_hour"]) % 24
    if not (0 < since(e["lorry_hour"]) < since(e["shift_start_hour"]) and 0 < e["lorry_wait_minutes"] <= 120):
        problems.append("the lorry must come after waking and before the shift, and wait 1-120 minutes")
    c = CLAW
    if not (0 < c["gentle_speed"] < c["speed"] and 0 < c["gentle_accel"] < c["accel"] and c["roll_speed"] > 0):
        problems.append("CLAW: gentle speed and acceleration must be positive and below the full ones")
    if not (0 < c["min_reach"] < c["max_reach"] <= 4 and 0 < c["min_height"] < c["carry_height"] < c["max_height"] <= 3
            and 0 < c["capture_radius"] <= 1):
        problems.append("CLAW: reach, heights or capture radius out of order")
    p = PENDANT
    if not (1 <= p["from_day"] <= p["loops_from_day"] and 2 <= p["max_points"] <= 32 and 0 < p["settle_seconds"] <= 2):
        problems.append("PENDANT: from_day <= loops_from_day, 2-32 points, settle 0-2 s")
    pendant_notes = [b for b in BEATS if b.get("world") == "pendant"]
    if len(pendant_notes) != 1 or pendant_notes[0]["day"] != p["from_day"]:
        problems.append("one note with world 'pendant' must come on PENDANT from_day")
    for key in ("keeper", "arm"):
        name = NAMES[key]
        if not (1 <= len(name) <= 16 and all(ch.isascii() and (ch.isalnum() or ch in " -'.") for ch in name)):
            problems.append(f"NAMES[{key}] must be 1-16 letters, digits, spaces or - ' .")
    days = [d["day"] for d in DAYS]
    if days != sorted(set(days)) or days[0] != 1:
        problems.append("DAYS must start at day 1, sorted, each day once")
    ids = [b["id"] for b in BEATS]
    if len(ids) != len(set(ids)):
        problems.append("beat ids must be unique")
    for b in BEATS:
        if b["when"] not in ("DayStart", "FirstCoin", "OrderPacked", "DayEnd") or b["kind"] not in ("Card", "Note", "Page"):
            problems.append(f"beat {b['id']}: unknown when/kind")
        if not b.get("body"):
            problems.append(f"beat {b['id']}: no text")
        if b["when"] == "OrderPacked" and b.get("count", 0) < 1:
            problems.append(f"beat {b['id']}: OrderPacked needs count >= 1")
    return problems
