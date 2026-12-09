# 12: GAME DESIGN: *Order No. 1* (v1.0, locked 2026-11-25)

**Status:** locked by the user on 2026-11-25 ("Lock it, start"). This is the Phase 7–8 game specification. It
replaces the mode and scoring plan formerly in `docs/07` (still in git history at tag gate-06) and drives Gate 07 in
`docs/04`. Changes need a DECISIONS.md row.

---

## 1. Title and pitch
**Order No. 1**: a cozy toy-factory game about one robot arm, one night keeper, and one order that never shipped.

You take the only job left: night keeper at *Meridian Works*, a toy factory shut for twenty-five years. One work
lamp, one old robot arm, a hopper of toys. You grab them by hand, claw-machine style, and pack them into order
boxes. Every box earns a little, and every upgrade makes the arm better. Then you teach the arm to do the job
itself, and the dark hall wakes up around you, section by section, until people come back.

Pinned at the top of the order board, from the very first night, is a faded child's letter: **Order No. 1**. One bear,
one blue ear, *"I'll come back for it."* The game never tells you to fill it.

The project and code stay *RoboCell*. *Order No. 1* is the game's title, and the Sandbox Lab inside it is called
"RoboCell Lab".

## 2. Decisions so far (user, 2026-11-25)
| # | Question | Decision |
|---|---|---|
| 1 | Setting | **Toy factory** |
| 2 | Length | **Finite**, with one hidden goal the player carries at the back of their mind and achieves at the end. The ending loops back to the opening, in the spirit of *The Lion King* and *Kantara* |
| 3 | Background earning | **None.** Nothing earns while the game is closed |
| 4 | Default control | Claude decides: **claw mode** by default; Engineer controls unlock through the story (§8) |
| 5 | Story | **Yes**, drawing on many films plus the user's references (§13) |
| 6 | Penalties | **Only where the story asks for them**, otherwise none (§15) |
| 7 | Name | Claude decides: **Order No. 1** |
| 8 | Gate 07 | §20 accepted with the lock |

## 3. What the references teach us
### Games and design writing
| Reference | Take | Avoid |
|---|---|---|
| **Unharvest** (SkorpionDev, out 7 Dec 2026): an incremental where your touch spreads; the world visibly and audibly changes; story "told through the world" | One tiny action that grows through upgrades. The world changing *is* the reward and the story | Its darker tone |
| **Leaf it Alone** (Eternity, 2025, about 95% positive): rake, sell, upgrade tools; short and linear; satisfying physics; praised for its upgrade pacing | Short and finite, tight upgrade cadence, objects you physically push around | Too few new verbs, a criticism some reviewers make |
| **Claw machines**: claw strength and payout are operator-tuned, and near-misses keep people paying | The ritual and the held-breath lift. Plush prizes | **Rigged odds.** Our uncertainty is honest and learnable |
| **Project Horseshoe "Cozy Games"**: safety, abundance, softness | No impending loss, opt-in activities, warm light, diegetic sound, pleasant ritual | Timers, scarcity, notifications, extrinsic rewards crowding out intrinsic ones |
| **PowerWash Simulator**: instant visible results, a completion ding, per-object progress | Per-box completion feedback | — |
| **The Math of Idle Games** (Pecorella): exponential cost curves | Costs tuned by headless simulation | An endless treadmill or prestige |
| **Clawsome / Kitty Claw**: physics claw games | There is an appetite for physical grabbing | Being only a claw machine |

### Films: one technique taken from each, never a character or plot copied
| Film | Technique we borrow | Where it lives in the game |
|---|---|---|
| **The Lion King** (1994) | **Bookends.** The closing sequence recreates the opening with a new generation, and a loss in the past gives the return its weight | The first and last shots are the same camera glide across the hall (§13.4). The founder's old accident is the loss |
| **Kantara** (2022) | **An inherited duty that repeats.** Shiva refuses the ritual his vanished father performed, takes it up at the end, and vanishes the same way, leaving a child to carry it on | You take the founder's place at the arm. The founder's interrupted program becomes yours to finish, and you record the next one for whoever comes after |
| **No Other Choice** (2025) | **A displaced worker in a machine-run building**, which critics read as a bitter win | *Inverted.* You were replaced by machines elsewhere. Here a machine becomes your companion and brings the people back |
| **Perfect Days** (2023) | **The same daily routine, each day slightly different**, with the routine as a choice rather than a prison | Every day opens with the same ritual (§13.3). Small things change each time |
| **Hugo** (2011) | **A machine holding a message from its maker** | The arm's half-finished Program 001 plays as a ghost and reveals more as you restore the factory |
| **The Lunchbox** (2013) | **A relationship carried only by notes** with someone unseen | Typed notes from "M.", the owner who hired you, appear in the board |
| **Up** (2009) | **A childhood promise kept late**, and a book whose blank pages mean something | The founder's notebook. Its last page is blank, and you fill it |
| **Toy Story 3** (2010) | **Toys passed to the next child** | The open-day child pins a new order at the end |
| **Cinema Paradiso** (1988) | **Coming back to a closed place from childhood**, and an old mentor's gift kept for you | The factory you return to, and the box the founder kept |
| **WALL·E** (2008) | **A lone machine doing its routine with care** | The arm before you arrive, still running its idle twitch in the dark |
| **Pinocchio** | **The old toymaker** | The founder, his workbench and his hand-painted toys |

## 4. Pillars
1. **The grab is the game.** If one grab isn't satisfying with zero upgrades, nothing else matters.
2. **Calm by default.** No timers, no lost progress. Consequences exist only where the story earns them (§15).
3. **Honest hands.** Every slip has a visible reason and a fix. There are no hidden odds.
4. **Automate yourself into a bigger job.** The robotics teaching lives in the automation upgrades.
5. **The factory wakes up.** Progress is seen and heard in the world.
6. **The story is in the world.** No cutscene you must watch. Letters, notes, the ghost program and the hall itself carry it.
7. **Testable by design.** The economy, grip rules and story beats are data plus Core logic, run in headless simulations.

The README and menu disclaimer ("training/teaching simulator, not a validated safety tool") stays.

## 5. Tone and setting
- **Place:** Meridian Works, the Phase 6 hall, as the whole world. One location, explored deeper.
- **Mood:** night, rain on the roof, a radio, warm lamps against the dark. Later: dawn light, voices, the truck reversing. Finally a bright open day.
- **The arm:** old, a little wobbly, and still twitching through the first motion of its last program when you arrive. You name it on night 1.
- **The keeper (you):** never seen, never voiced, never gendered. You type a name for your badge on night 1, and that name matters at the end (§13.4).
- **Art:** clean, stylised and readable (the Tier A kit) with warm lighting and chunky bright toys. Prop packs can upgrade it later.

## 6. The loop at four scales
| Scale | Length | What happens | Satisfaction |
|---|---|---|---|
| **Grab** | 5–15 s | Move over a toy, lower, close, lift, carry, drop in the box | The lift. The clunk into the box |
| **Order** | 1–3 min | A ticket ("3 ducks, 1 bear") fills a box. It seals and rides out | Ding, flaps fold, stamp, coins tick up |
| **Day** | 15–25 min | Morning ritual, the day's orders, the evening truck and receipt, then the workbench | Something new to try tomorrow |
| **Arc** | 6–9 h, 20 days, three acts | Night → Dawn → Day: the factory, the people and the hidden goal | The ending (§13.4) |

After the ending, an **open shift** keeps the factory running for anyone who wants to keep optimising. No new story.

## 7. The grab (make-or-break)
Grip quality is a pure Core function of:
- **centre offset:** distance from the toy's grasp point;
- **angle error:** yaw error against the toy's grasp axes;
- **tool fit,** **tool level** and **pad wear;**
- **toy softness and mass.**

It produces one of four outcomes:

| Outcome | What the player sees | Typical cause |
|---|---|---|
| Secure | Toy snaps level, a soft click | Centred, right tool |
| Wobbly | Toy swings; the carry must be gentle | Slightly off, or a heavy or soft toy |
| Slips on lift | Fingers close, toy pops out | Off-centre, wrong tool |
| Slips in transit | Drops if acceleration exceeds the grip's limit | Fast moves with a wobbly grip (motion profiles fix this) |

- **Before closing,** a ring under the gripper shows predicted quality (green, amber, red). It can be switched off.
- **After a slip,** a small tag gives the reason ("off-centre 3 cm", "plush needs soft fingers", "too fast").
- **Determinism:** Core decides grip and slip from state, with no random payout. Only the hopper pile is random, and it is seeded. Chaos animates the tumble and reports back through an `Observe*` call, like today's `ObserveDrop`, so replays still match.
- **Juice:** servo whine, a duck squeak, a plush thump, box flaps, the completion ding, a slight camera lean on the lift.

## 8. Controls (decided)
- **Claw mode (default, the whole early game):**
  - Keyboard and mouse: WASD or mouse-drag moves the gripper over the table. Hold right mouse or Q/E to lower and raise. Left click or Space closes or opens. It lifts automatically after a grip; this can be turned off.
  - Gamepad: left stick moves, triggers lower and raise, A grips.
  - The game drives the joints through IK.
- **Teach pendant (from day 3, a story item):** record the claw poses you just did, then play them back, loop them and set the speed. This is today's `TeachState` with a friendlier front end.
- **Engineer controls (from day 6, unlocked by a notebook page):** direct joint jog (1–5), click-to-reach IK and the elbow toggle. These are today's Classic controls, offered as a "the founder's way" option.
- No timed input is ever required. Holding can be set to toggle. Every control can be rebound (Phase 8 settings).

## 9. Toys (replace Sierpinski parts in the game)
| Toy | Shape | Grasp | Best tool | Value | From |
|---|---|---|---|---|---|
| Wooden block | Cube with a painted letter | Forgiving | Any | ★ | Day 1 |
| Ball | Striped sphere | Rolls when nudged | V-jaws, suction | ★★ | Day 2 |
| Rubber duck | Spheres and a cone | One good axis | Soft fingers | ★★ | Day 4 |
| Toy train car | Box on cylinders | Long axis, heavier | Wide jaws | ★★★ | Day 7 |
| Plush bear | Spheres; soft | Squishes; slips if squeezed hard or carried fast | Soft fingers, smooth motion | ★★★★ | Day 10 |
| Tin robot | Boxes, metal | Heavy | Magnet | ★★★★ | Day 14 |

- **Readable without colour:** every toy has a distinct silhouette and a pattern or letter.
- **Sierpinski parts** stay as the Classic part in RoboCell Lab, with parity tests unchanged. In the story, a **golden Sierpinski pyramid** sits on the founder's shelf. It was the first toy Meridian ever made, a student project, and a nod to the original course project.

## 10. Tools (end effectors)
Swapping costs about 4 s at the tool stand. Each tool is a real robotics idea.

| Tool | Good for | Bad for | From |
|---|---|---|---|
| Old jaws (worn pads) | Blocks | Round or soft toys | Start |
| Rubber pads | Everything a bit better | — | Day 1 |
| V-jaws | Balls | Flat toys | Day 2 |
| Suction cup | Flat tops | Plush, balls | Day 5 |
| Wide jaws | Train cars | Small toys | Day 7 |
| Soft fingers | Ducks, plush | Heavy toys | Day 9 |
| Magnet | Tin robots | Non-metal toys | Day 14 |

## 11. Orders and economy
- **Orders** are pinned to the board in the training corner (zone I). There are no timers. An optional rush card offers a bonus for players who *choose* pressure.
- **Box stars** are per order, never a fail:
  - ★ complete;
  - ★★ no drops;
  - ★★★ neatly packed.
- **Currency:** coins. Tokens from ★★★ boxes are spent only at the break-room claw machine (§16).
- **Costs:** `cost(level) = base × growth^level`, with growth around 1.12–1.18. All values live in a script-generated `UEconomyAsset`.
- **Running costs:** the energy meter becomes an electricity line on the evening receipt. This gives efficiency upgrades a purpose and can never put you in debt.
- **Pacing targets** (checked by the headless simulation in §19):

| Milestone | Target time |
|---|---|
| First coins | under 1 min |
| First upgrade | under 4 min |
| Teach pendant | day 3 |
| A new verb, toy or tool | every 15–25 min |
| Second cell | day 8 |
| Ending | 6–9 h |

## 12. The automation arc (the robotics curriculum)
| Day | The player gets | Real concept | Existing system |
|---|---|---|---|
| 1 | Claw control | Cartesian jogging, IK | `commandIK`, reach rings |
| 1 | Grip ring and slip reasons | Grasp quality | `graspAligned`, physical grasp |
| 3 | Teach pendant | Waypoints, programs | `TeachState` |
| 4 | Loops and speed | Cycle time | Teach loops and speed |
| 5 | Conveyor in place of the hopper | Material flow | `Conveyor` |
| 6 | Colour and shape sensor; Engineer controls | Vision; forward and inverse kinematics | Conveyor scan, Classic controls |
| 7 | Auto sort routine | State machines | `Behaviour` FSM |
| 10 | Smooth motion profiles | Trapezoid and S-curve | Motion profiles |
| 8/12/16 | Cells 02–04 run your saved programs while you play | Fleet automation | Neighbouring cells |
| 8+ | Safety kit, as people return | Zones, light curtain, E-stop, interlocks | Safety guards, worker traffic |
| Any time | RoboCell Lab | Raster, clipping, matrices | Sandbox Lab, unchanged |

## 13. Story
### 13.1 The hidden goal
**Order No. 1.** On night 1 the board is empty except for one faded, hand-drawn letter in a plastic sleeve:
*"Dear Meridian, please make me a bear with one blue ear like my old one. I'll come back for it."* The signature is
smudged by an old water stain.

- It is **never** a quest, never in an objectives list, and never mentioned by any note.
- It cannot be "accepted". It just stays pinned at the top of the board every single day, and the morning ritual's camera always passes over it.
- Everything the player unlocks happens to be what that order needs: plush, soft fingers, smooth motion, the paint bench (for one blue ear) and safety.
- The player works it out on their own. That is the goal at the back of the head.

### 13.2 The second thread: Program 001
- When you first power the arm, it plays its last saved program as a ghost: a slow reach into empty air, a soft close, a turn toward a bench that isn't lit yet. Then it **freezes mid-reach**. The pendant reads *PROGRAM 001: INTERRUPTED*.
- Each act lets more of the ghost play as the factory gets what the motion needs (soft fingers, the plush line, the paint bench).
- In Act III you finally see the freeze for what it was: someone pressed the E-stop.

### 13.3 The daily ritual (Perfect Days)
Every day opens the same way:
1. The lamp clicks on and the radio comes on.
2. The camera glides past the board and Order No. 1.
3. The arm wakes and plays the opening seconds of Program 001.

Every day ends the same way: the truck leaves, the receipt prints, and sometimes there is a notebook page. Something
small changes each day: weather, a new letter, one more row of lights, a new note from "M."

### 13.4 Three acts and the ending
| Act | Days | World | Story beats (all data rows) |
|---|---|---|---|
| **I: Night** (alone) | 1–7 | One lamp → the first hall lights, the dock opens, the crane moves | The job listing ("Night keeper. Must like quiet." Signed "M."). You name the arm and your badge. Founder's notebook pages teach the arm's ways warmly. Toy-shop letters. M.'s typed notes ("The lamp switch sticks. Hit it twice. — M.") |
| **II: Dawn** (people return) | 8–15 | Cells 02–03 wake, workers walk the aisles, the control room opens | The foreman, then a teenage apprentice, arrive: the next keeper, the seed of the loop. The open-day photos on the office wall show a child with a one-eared bear, the face out of focus. Notebook pages circle "the night of the jam": the founder reached into the running cell to clear a stuck plush, there was no light curtain then, the arm caught his hand, he pressed the E-stop, and he closed the factory. The light curtain the foreman asks for now means something. Day 15 is inspection day |
| **III: Day** | 16–20 | Cell 04 and the paint bench, rain days, storage full of your boxes | The ghost plays through to its freeze. The founder's page: *"I never finished her bear. Never again without the curtain."* A flyer announces Open Day. On day 19 Program 001 becomes completable. **Nothing prompts you.** The pendant just shows it as runnable |

**The ending:**
1. When the player chooses to run Program 001 with the curtain armed, the ghost and the real arm move as one. The arm paints one ear blue, packs the bear in the old box and seals it. It is the only grab in the game the arm does entirely itself, and it is the founder's motion.
2. **Open Day.** The dock fills with visitors. An old man with a stiff hand walks in: "M.", the founder. He reads the box label: *Order No. 1*. He takes the letter from the board and wipes the sleeve, and the smudged signature reads **the name you typed on night 1**.
3. He says, in text only: *"You came back for it."* Then, after a beat: *"I hoped it was you."* It stays ambiguous whether he knew when he hired you.
4. A child at the open day pins a new hand-drawn letter to the board: "a duck with a red hat — I'll come back for it."
5. **The bookend shot.** The same camera glide as night 1, across the now bright and busy hall, down to the lamp over Cell A. The pendant offers *Record PROGRAM 002*. The founder's notebook opens to its last page, which is blank and yours. Credits.

The loop:
- **Kantara:** the duty passes on. The founder's unfinished program is completed by you, and you leave the next one.
- **Lion King:** the same shot, a new generation.
- **Toy Story 3:** a new child's order.

### 13.5 Writing rules
- Text only: no dialogue trees, voice or required cutscenes. The ending sequence is the one scripted camera move, and it can be skipped.
- Every line is a string-table entry (localisation-ready). The founder's notebook pages double as the Academy lessons, a warm voice explaining a robotics idea.
- The keeper is never gendered or described. The founder is the only named character on screen, as "M." until the end.
- The tone is warm, a little melancholy and never cruel. The accident is in the past, off-screen, and survived.

## 14. The factory wakes up (progression you can see)
| Zone | Starts | Wakes | Changes |
|---|---|---|---|
| A, Cell A | One lamp | Day 1 | Cell lights. The radio turns on at the first coin |
| I, training corner | Dark board | Day 1 | Order board, notes, Order No. 1 |
| C, main hall | Dark | Days 2–14 | Bays light row by row. Its arm lines wake one a night with a note from M. (play-test 5, stage 4): the east line at night 1's first coin, the west line with night 2's first box, the stacker with night 3's |
| H, dock | Shut | Day 3 | Door rolls up and the evening truck arrives |
| F, crane | Still | Day 6 | The crane moves stock. Fans spin |
| D, cells 02–04 | Covered | Days 8, 12, 16 | Each runs your saved programs |
| G, control room | Locked | Day 12 | Overview, plus the open-day photos |
| E, storage | Empty racks | Over time | Racks fill with your boxes |
| People | None | Day 8 on | Foreman, workers, apprentice, then open-day visitors |
| Theme | Night | Act III | Dawn, then full Day for Open Day. Rain is random cozy weather |

## 15. Safety and penalties (only where the story asks)
- **Act I:** nobody to protect, so no safety rules, just the grab.
- **Acts II–III:** people walk the floor. The arm pauses politely when someone enters the zone. Nothing is lost by that.
- **The story-backed consequence:** the founder's accident is the reason the factory closed, so this is the one place the game pushes back. Using the **bypass key while a person is inside**:
  - triggers an immediate halt;
  - flickers the Program 001 ghost, showing the freeze;
  - sends the crew home for the day: the day ends early and that day's remaining orders roll over.
  
  No coins are taken. A calm notebook card explains the real reason (ISO-style restricted space, an inspiration, not a compliance claim).
- **Program 001 will not run without the light curtain armed.** That is the founder's rule, and the story's lock.
- An optional **Strict shift** setting turns the docs/07 point penalties back on for players who want them.

## 16. Side activities
- **Break-room claw machine:** tokens from ★★★ boxes win plush collectibles for your cell shelf. It uses the same grab code with a weaker claw, and the odds are honest: a skilled grab always works.
- **RoboCell Lab:** everything from Phases 2–5, unchanged.
- **Photo mode:** Phase 9.

## 17. Guardrails (we will not)
- Use rigged odds, manufactured near-misses or hidden payout rates.
- Add daily streaks, notifications, FOMO timers, energy-to-play or offline earning.
- Take away progress or create running-cost debt.
- Lock the ending behind skill walls. Program 001 runs itself once its prerequisites are unlocked. Getting there needs time and upgrades, not precision.

## 18. What happens to the docs/07 plan
| docs/07 item | Becomes |
|---|---|
| Academy (10 lessons) | Founder notebook pages |
| Shift campaign (12 shifts) | 20 days in three acts |
| Safety Inspector | Day 15 inspection day |
| Daily Shift, leaderboards | Dropped in v1 |
| Sandbox Lab | RoboCell Lab, kept |
| Score, combo, penalties | Coins, box stars and slip reasons, plus the story-backed safety consequence (§15) and an optional Strict shift |
| XP, ranks, perks | Factory restoration and tools |
| Achievements (≥ 25) | A sticker book in the notebook, tied to real events |
| Incident Director | Gentle happenings (jam, a ball rolls off, a power flicker, a worker wanders in) |
| Replays and ghost | Kept, and now carrying the story (Program 001) |
| Save/load, migration | Kept. Built 2026-11-27 (`game/Save.h`): the game continues from its save and saves as you play; see GATE-07 "Save and load" |

## 19. How we test it
| What | How |
|---|---|
| Grip and slip rules | Pure Core unit tests per toy × tool × offset (at least 40, the docs/07 bar) |
| Economy and pacing | A headless day simulator plays scripted strategies through 20 days in seconds and fails CI when a §11 target drifts |
| Story beats | A beat table `(id, condition, string key, world change)`. The bot asserts every beat fires in order, including the ending beats and the badge name appearing in the letter's signature |
| Safety consequence | A Core test: bypass with a person in the zone ends the day early, and bypass with nobody inside does not |
| Full playthrough | A smoke bot plays day 1 in the factory (grab, pack, buy rubber pads, save, reload). A later gate fast-forwards to the ending |
| Determinism | The replay check is extended to a recorded day 1 |
| Feel | Review screenshots plus a short clip of grabs per toy, reviewed by the user |

## 20. Gate 07
- The grab prototype is reviewed and accepted by the user.
- Days 1–3 are playable.
- The economy simulation is within the pacing targets.
- The grip and economy tests pass.
- Save round-trip and migration tests pass.
- The smoke bot plays day 1.
- All data lives in script-generated DataAssets.

The full 20-day story, Acts II–III and the ending land in Gate 08, with UI, audio and polish.

## 21. Defaults in force (the user may change them)
- **The founder's name:** shown only as "M." until the end. Default: *Mohan Meridian*, never spoken in full until the ending card. The user may prefer another name.
- **The arm's name:** chosen by the player. The founder's name for it appears in the notebook.
- **The radio:** generated ambient music only (docs/11 licensing).

## 22. Build order
1. Done 2026-11-25: docs/01 pillars and R5, docs/03 classes, docs/04 Phase 7/8, and docs/07 reduced to the requirements it still carries.
2. **Grab prototype** in the factory: four toys, claw mode, grip ring, slip reasons, hopper pile, one order box, coins, two upgrades. The user reviews the feel.
3. Then days 1–3, the economy simulation and the first story beats.

## 23. The keeper on foot (play-test 5, 2026-11-26)
The user asked to walk the factory freely, to work the arm from the controls desk, to have a clock with shift hours and
targets, and to have free time to roam or sleep. They also asked for a lorry that brings mail each evening and leaves
with the boxes, conveyors to and from the bench, fake arm lines, sky and scenery, and a world boundary only the lorry
crosses. This changes how the game is seen: the keeper is no longer an off-screen camera but a person in the hall.

**Built (stage 1):**
- **The keeper** is a third-person character (the UE5 mannequin, khaki work clothes, a shoulder lantern). WASD walks
  relative to the camera, Shift runs, Space jumps, the mouse looks, the wheel sets the camera distance. Walls, racks,
  the bench, the desk, the dock door and the boundary fence stop it. The keeper is presentation only: Core never knows
  where it is, so replays and the pilot are unchanged.
- **The controls desk** at the open corner of the cell replaces the pendant on a stick. It is a standing console: a
  cabinet, a sloped panel with a joystick, the grip button, keys and an emergency stop, a screen hood and a stack
  light. **E** at the desk takes the controls: the view goes to the bench camera and the claw answers as before. **Tab**
  or **Esc** steps away. The desk answers the claw: the joystick leans the way the claw moves, the grip button lights
  while a toy is held, the stack light is green through the shift and amber in the morning and evening, and the screen
  shows the night, the order, what it still needs and what the claw is doing.
- **The board** can be read: **E** in front of it opens M.'s notes on a card (A/D turn them).
- **The site:** a staff door in the south wall, grass round the hall, lamp posts, and a fence round the site. The east
  gate is the lorry's; an invisible wall keeps the keeper in.

**Built (stage 2, the clock):** the user chose a night shift (the story stays a night keeper's) and a receipt on time
whatever was packed.
- **A 24-hour clock in Core** (deterministic, replay-hashed, in the economy data): a whole day in 20 minutes of play
  (1.2 clock minutes a second). The keeper wakes at 18:30; the shift starts by itself at 20:00 (or earlier from the
  desk) and ends at 04:00 with the night's target of boxes; if the clock runs out first, the receipt prints with what
  was packed and no other penalty. Off duty, the keeper roams or sleeps; staying up, the next night begins at 18:30.
- **Sleeping:** a cot by the west wall. E there after the shift fades to the next 18:30; before or during the shift it
  says when. Space on the receipt at the desk sleeps too.
- **The sky:** a sun that rises at 06:00 and sets at 18:00 (east to south to west), a cool moon that keeps the tuned
  night look, and fills and fog blended between the Night and Day themes by daylight. Daylight through the skylights
  by day; through the shift it is night.
- **The time** is on the HUD, on the desk's screen and on a clock on the hall's north wall.

**Built (stage 3, the lorry and the mail):**
- **The lorry** comes every evening, from night 1. It drives down a road from the east, through the gate (a leaf that
  slides open for it), swings north in the yard and backs round to the dock door, which rises in two panels. It is at the
  dock at 19:00, waits 20 minutes while the boxes go on, and pulls straight out the way it came. Core knows only the two
  moments (19:00 the mail is in, 19:20 the dock's boxes are gone); the drive follows the clock in presentation.
- **The post:** tonight's orders are written when the keeper wakes and come in the post with M.'s notes for the night.
  The post terminal by the dock shows how many letters wait; E there opens them (A/D turn them). Reading an order puts
  it on tonight's list (the HUD shows the list before the shift); reading a note pins it on the board. The desk starts
  the shift early only once everything is read; at 20:00 anything unread is opened for you, so a night never stalls.
- **The packing line:** two belts run at bench height from the bench to the dock through a gap in the cell fence. When
  an order is packed, its box is taped shut and rides the outfeed belt to the dock, where full boxes queue for the lorry;
  an empty slides in on the infeed belt from a box folder at the dock and is pushed onto the bench. The lorry takes the
  queued boxes the next evening, one by one.
- **Story text:** the job listing now says orders come by the evening lorry, the first-coin note says the belt takes
  the boxes to the dock, and night 3's truck note is about the driver (the dock no longer waits for it to open).

**Built (stage 4, the rest of the factory):**
- **Three arm lines** in the hall, each a belt that indexes one pitch every few seconds with arms beside it. Line 1 (east
  of the cell) makes wooden blocks: an arm lifts a raw block from a bin onto the belt, one paints it, one stamps a pale
  tile on top, the last swings it into a tote. Line 2 (west, by Cell 02) makes balls: load, paint, unload. Line 3, the
  stacker in the south bay, takes cartons that come through a strip curtain in the south wall and stacks them twelve to
  a pallet.
- **They wake with the story** (§14: the hall wakes up). A line sleeps dark, its arms folded, until a note from M. wakes
  it: the east line at night 1's first coin ("Listen: the east line has woken up to keep you company"), the west line
  with night 2's first box, the stacker with night 3's. Its lamps stutter on, its arms unfold, and a toast says so.
  Awake, a line works through the shift (green stack light) and rests the rest of the night (amber), finishing the
  cycle it is in. Core knows only which notes fired (the beats' world changes `line_east`, `line_west`, `line_south`);
  the arms and toys are presentation.
- **Outside the fence:** land to the horizon with fields and hedges, clumps of trees with clearings between them, a
  village to the west whose windows are lit at night, a farm with a barn and a silo and a water tower to the north,
  poles and wires along the road, a railway embankment the road passes under (the lorry comes and goes in the dark of
  its bridge), and hills all round with a far blue range behind them.

**Built since (2026-12-09):** the teach pendant (night 3; loops and speed night 4), the badge and the arm's names, the
claw's feel in `DA_Claw`, and the 20-night pacing simulation (docs/pacing.md); see GATE-07. Gate 07's criteria all have
evidence; it waits on the user's play-test and a commit.

## Sources
- Unharvest: https://store.steampowered.com/app/5138990/Unharvest/ · https://impress.games/press-kit/skorpiondev/unharvest
- Leaf it Alone: https://store.steampowered.com/app/3981100/Leaf_it_Alone/ · https://www.gaming.net/reviews/leaf-it-alone-review-pc
- No Other Choice ending: https://www.inverse.com/entertainment/no-other-choice-ending-explained-park-chan-wook-lee-byung-hun-ai · https://www.rollingstone.com/tv-movies/tv-movie-reviews/no-other-choice-review-park-chan-wook-1235487136/
- Kantara ending: https://filmcompanion.in/features/kantara-ending-explained-in-detail · https://wikipedia.com/wiki/Kantara_(film)
- The Lion King bookends: https://studiobinder.com/blog/the-lion-king-script-screenplay-pdf-download · https://www.wikipedia.com/wiki/Lion_King
- Perfect Days: https://www.rogerebert.com/reviews/perfect-days-film-review-2024 · https://npr.org/2024/02/14/1231136161/perfect-days-review-wim-wenders
- Claw machines: https://www.vice.com/en/article/arcade-experts-explain-how-claw-machine-works · https://www.startribune.com/yuen-can-the-new-wave-of-claw-machines-get-kids-hooked-on-gambling/601362395
- Cozy games: https://lostgarden.com/2018/01/24/cozy-games/
- PowerWash Simulator: https://kotaku.com/powerwash-sim-devs-on-making-cleaning-fun-advanced-cro-1847319502
- Idle math: https://gamedeveloper.com/design/the-math-of-idle-games-part-i
- Claw games: https://www.gematsu.com/2025/12/wholesome-claw-machine-game-clawsome-to-be-published-by-whitethorn-games
