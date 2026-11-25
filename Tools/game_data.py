"""Order No. 1 game data (docs/12): the one authoring source for toys, tools, the economy, days and story beats.

Tools/create_game.py writes it into DataAssets under /Game/RoboCell/Data/Game (DA_OrderNo1 and the rows it lists).
Core's defaultGameData() mirrors these numbers for headless tests, and RoboCell.Sim.GameData fails if the two
drift apart, so change both together, then run Tools/smoke.ps1 (or Tools/ci_local.ps1).
Text is in English; every string becomes an FText in the assets (localisation-ready, docs/12 §13.5).
"""

# In ToyKind order (Core): block, ball, duck, bear. Sizes are Core units (1 = 50 cm).
TOYS = [
    dict(id="block", name="Wooden block", half_width=.15, height=.30, mass_kg=.20, softness=.0,
         centre_tolerance=.14, yaw_period=90, yaw_tolerance=50, coins=1, from_day=1),
    dict(id="ball", name="Ball", half_width=.16, height=.32, mass_kg=.15, softness=.1,
         centre_tolerance=.12, yaw_period=0, yaw_tolerance=0, coins=2, from_day=2),
    dict(id="duck", name="Rubber duck", half_width=.12, height=.30, mass_kg=.10, softness=.3,
         centre_tolerance=.11, yaw_period=180, yaw_tolerance=45, coins=2, from_day=4),
    dict(id="bear", name="Plush bear", half_width=.15, height=.42, mass_kg=.12, softness=.8,
         centre_tolerance=.12, yaw_period=180, yaw_tolerance=70, coins=3, from_day=10),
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
)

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
         body="Meridian Works, Cell A.\nOne arm, one hopper, orders on the board.\nNo experience needed. Must like quiet.\nKeys are under the lamp.",
         signature="M."),
    dict(id="note_lamp", day=1, when="DayStart", kind="Note",
         body="The lamp switch sticks.\nHit it twice.", signature="M."),
    dict(id="note_first_coin", day=0, when="FirstCoin", kind="Note",
         body="Your first box. Good.\nLeave them by the door.\nI collect before dawn.", signature="M."),
    dict(id="page_grips", day=1, when="DayEnd", kind="Page", title="On grips",
         body="A hand is only as good as where it closes.\nOver the middle, square to the faces,\nand even an old jaw holds.\nWhen a toy slips, it tells you why.\nListen to it."),
    dict(id="note_balls", day=2, when="DayStart", kind="Note",
         body="Balls tonight.\nFlat jaws hate round things.\nThere is a V-jaw on the bench.", signature="M."),
    dict(id="note_tea", day=2, when="OrderPacked", count=3, kind="Note",
         body="Halfway. There is tea\nin the break room.\nNobody has drunk it in years.", signature="M."),
    dict(id="page_round", day=2, when="DayEnd", kind="Page", title="On round things",
         body="A ball touches a flat jaw at one point a side.\nCut the jaw into a V and it touches at two.\nMore contact, less roll.\nThat is the whole trick, and half of robotics."),
    dict(id="note_truck", day=3, when="DayStart", kind="Note", world="dock",
         body="The truck comes tonight.\nThe dock door is open.\nThey take whatever is packed.", signature="M."),
    dict(id="page_rhythm", day=3, when="DayEnd", kind="Page", title="On rhythm",
         body="The driver keeps the same route every night,\nthe same turns at the same pace.\nA good program is the same:\nthe same moves in the same order,\nuntil it can run without you."),
]


def check():
    """Static checks that need no engine (run by create_game.py before writing anything)."""
    problems = []
    if [t["id"] for t in TOYS] != ["block", "ball", "duck", "bear"]:
        problems.append("TOYS must be block, ball, duck, bear (Core ToyKind order)")
    if [t["id"] for t in TOOLS] != ["jaws", "vjaws", "soft"]:
        problems.append("TOOLS must be jaws, vjaws, soft (Core ToolKind order)")
    for tool in TOOLS:
        for toy in TOYS:
            fit = tool["fit"].get(toy["id"])
            if fit is None or not 0 <= fit <= 1:
                problems.append(f"{tool['id']} needs a 0..1 fit for {toy['id']}")
    if [u["id"] for u in ECONOMY["upgrades"]] != ["pads", "vjaws"]:
        problems.append("upgrades must be pads, vjaws (Core Upgrade order)")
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
