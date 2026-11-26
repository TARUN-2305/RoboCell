"""Factory recipe. Dimensions and positions are centimetres in Unreal world space."""
import math
from collections import defaultdict

FLOOR = -125
STAFF_DOOR = (-315,-135)      # x range of the staff door in the south wall
SITE = (-3300,4050,2700)      # boundary fence: west x, east x, +-y
GATE_HALF = 380               # the lorry's gate in the east fence spans y +-GATE_HALF
CAMERAS = {
    "Cell_Orbit_Default": ((-640,-530,265), (5,0,15)),
    "Cell_Top": ((0,0,620), (0,0,0)),
    "Gripper_Cam": ((0,0,0),(1,0,0)),  # attached to the live arm by the controller
    "Hall_Wide": ((-1690,-1130,380), (180,125,50)),
    "ControlRoom_View": ((-1000,1010,350), (100,-280,0)),
    "Dock_Exterior": ((3550,-1600,300), (2300,150,20)),
    "Operator_FirstPerson_ZoneEdge": ((-160,-300,40), (15,0,15)),
    "Night_Theme_Cell": ((-560,-480,205), (85,35,20)),
}
COLORS = {
    "concrete": (103,116,114), "seam": (66,77,78), "cladding": (171,184,178),
    "ivory": (219,218,197), "graphite": (44,58,61), "steel": (85,106,109),
    "girder": (64,96,103), "amber": (235,157,45), "hazard": (240,192,67),
    "lane": (103,146,129), "oxide": (169,70,46), "navy": (30,61,73),
    "glass": (111,193,198), "pane": (22,32,34), "lamp": (251,235,173), "carton": (173,132,86),
    "kraft": (201,162,111), "wood": (147,105,66), "rubber": (49,52,52),
    "screen": (60,183,180), "leaf": (72,101,79), "skyline": (119,138,145),
    # Lit lamps on the controls desk (emissive, like "lamp" and "screen").
    "go": (92,224,124), "caution": (255,176,64), "display": (34,104,108),
    # Outside the fence (play-test 5, stage 4). "window" is lit (emissive), kept dim and warm.
    "meadow": (60,84,60), "meadow_dark": (50,72,52), "field": (118,114,72), "crop": (80,100,60), "foliage": (56,82,56),
    "pine": (38,62,50), "bark": (76,60,48), "hill": (52,72,64), "range": (82,98,108), "brick": (146,90,70),
    "tile": (110,62,50), "window": (190,128,64), "pane_dark": (36,42,46),
}

# The controls desk (play-test 5): a standing console at the open south-west corner of the cell. The keeper stands at
# (-285,-286) facing +y (RoboCellGameMode.cpp ConsoleSpot); the desk's front rail is at y=-245.
DESK = (-285,-215)
WALL_CLOCK = (225,300)   # x and z of the hall clock's centre on the north wall (play-test 5, stage 2)
COT = (-1940,-1050)      # the keeper's cot along the west wall
DESK_SLOPE = 20       # the control panel rises away from the keeper, degrees
# The packing line (play-test 5, stage 3). The order box sits on the bench at (100,-80) (Core boxPos); full boxes ride
# the outfeed belt east to the dock and queue at its end for the lorry, empties come back on the infeed belt from a box
# folder at the dock. Both belts run at bench height (their tops at z=0, like the bench) through a gap in the cell fence.
BELT_OUT_Y, BELT_IN_Y = -80, -140
BELT_X = (230, 1820)          # from just off the bench's east edge (x=225) to the dock
BELT_SPACING = 55             # boxes queue this far apart
TERMINAL = (1770,-330)        # the post terminal by the dock; the keeper reads it from the west
TRUCK_DOCK = (2371,10)        # the lorry's centre when it is backed up to the dock door (its rear at x=2011)
GATE_SLIDE = 800              # the east gate slides north this far to open
ROAD_END = 6900               # the road runs east from the gate to here

def desk_point(u, v, h=0):
    """A point on the desk's sloped panel: u across it (+x, the keeper's left), v up the slope from the front edge,
    h out of the surface."""
    a=math.radians(DESK_SLOPE)
    return (DESK[0]+u, -242+v*math.cos(a)-h*math.sin(a), -29+v*math.sin(a)+h*math.cos(a))

# Children use local positions when their pivot is non-zero. All speeds are per second.
MOTIONS = {
    "Crane": ((0,0,0),(0,400,0),.13,0),
    # Posed by the game from the clock (ARoboCellDock): the lorry turns and drives about its centre, so its parts are
    # local to TRUCK_DOCK; the dock door's two panels rise into the header (phase 1 is open), the gate slides open.
    "Truck": ((TRUCK_DOCK[0],TRUCK_DOCK[1],0),(0,0,0),0,0),
    "DockDoor": ((0,0,0),(0,0,262),0,0), "DockDoorLow": ((0,0,0),(0,0,519),0,0),
    "Gate": ((0,0,0),(0,GATE_SLIDE,0),0,0),
    "Fan0": ((-900,-550,457.5),(0,0,0),0,75), "Fan1": ((900,350,457.5),(0,0,0),0,82),
    "Arm2": ((-900,60,0),(0,0,0),.55,0), "Arm3": ((850,810,0),(0,0,0),.45,0),
    "Arm4": ((1220,-900,0),(0,0,0),.63,0), "Rain": ((0,0,0),(0,0,0),0,0),
    # Posed by the game, not by time (ARoboCellArm::RefreshDay): the joystick tilts with the claw stick; the *Lit
    # lamps show while the claw holds a toy (grip), during the shift (green) and in the morning and evening (amber).
    "DeskStick": (desk_point(-24,26),(0,0,0),0,0), "DeskGripLit": ((0,0,0),(0,0,0),0,0),
    "DeskGreenLit": ((0,0,0),(0,0,0),0,0), "DeskAmberLit": ((0,0,0),(0,0,0),0,0),
    # The wall clock's hands, turned by the game to the clock's hour (ARoboCellArm::RefreshDay).
    "ClockHour": ((WALL_CLOCK[0],1380.5,WALL_CLOCK[1]),(0,0,0),0,0), "ClockMinute": ((WALL_CLOCK[0],1379.5,WALL_CLOCK[1]),(0,0,0),0,0),
}

def wall_clock(box, cylinder):
    """The hall clock (play-test 5, stage 2) on the north wall, in front of the cladding ribs, facing the hall (-y).
    Hour marks run clockwise as seen from the hall: the viewer's right is -x, and a positive pitch turns +z toward -x."""
    x,z=WALL_CLOCK
    face=(0,0,90)   # a cylinder's axis along y
    cylinder("clock_back","graphite",x,1385,z,124,124,4,rotation=face)
    cylinder("clock_face","ivory",x,1382.5,z,112,112,1,rotation=face)
    for h in range(12):
        a=math.radians(h*30)
        long=h%3==0
        r=46 if long else 49
        box("clock_mark","graphite",x-math.sin(a)*r,1381.5,z+math.cos(a)*r,3 if long else 2,1,12 if long else 6,rotation=(h*30,0,0))
    box("clock_hand","graphite",0,0,11,4,1,28,motion="ClockHour")
    box("clock_hand","graphite",0,0,17,2.5,1,42,motion="ClockMinute")
    cylinder("clock_cap","amber",x,1378.5,z,7,7,1,rotation=face)

def rest_corner(box, cylinder):
    """Where the keeper sleeps (play-test 5, stage 2): a cot along the west wall with a locker and a small lamp.
    RoboCellGameMode.cpp's Cot point is the cot's centre."""
    x,y=COT
    box("cot_frame","steel",x,y,FLOOR+31,84,199,6)
    for dx in (-38,38):
        for dy in (-94,94): cylinder("cot_leg","steel",x+dx,y+dy,FLOOR+14,4,4,28)
    box("cot_mattress","navy",x,y,FLOOR+40,78,192,12)
    box("cot_pillow","ivory",x,y-78,FLOOR+50.5,50,28,9)
    box("cot_blanket","oxide",x,y+30,FLOOR+47.5,80,112,3)
    box("rest_table","wood",x-10,y+140,FLOOR+22.5,40,40,45)
    cylinder("rest_lamp_base","graphite",x-10,y+140,FLOOR+46.5,12,12,3)
    cylinder("rest_lamp_stem","steel",x-10,y+140,FLOOR+59,2,2,22)
    cylinder("rest_lamp_shade","lamp",x-10,y+140,FLOOR+75,16,16,10)
    box("rest_locker","girder",-1962,y-160,FLOOR+95,60,50,190)

def controls_desk(box, cylinder, prop, sign):
    """The controls desk (play-test 5: "just a cuboid on a cuboid"). A cabinet on a plinth, a sloped control panel
    with a joystick, the grip button, keys and an emergency stop, a screen hood and a stack light."""
    x,y=DESK
    tilt=(DESK_SLOPE,90,0)    # local x up the slope, local y toward -x, local z out of the panel
    hood=(-12,90,0)           # the screen hood leans back
    a=math.radians(DESK_SLOPE)
    def out(h): return (0,-h*math.sin(a),h*math.cos(a))
    # Cabinet: a recessed plinth, a door with a handle, side vents and a nameplate facing the keeper.
    box("desk_plinth","graphite",x,-206,FLOOR+5,80,44,10)
    box("desk_cabinet","cladding",x,-206,FLOOR+52,88,52,84)
    box("desk_door","steel",x,-233,FLOOR+48,76,2,60)
    box("desk_handle","graphite",x-30,-234.5,FLOOR+50,3,1,22)
    box("desk_nameplate","graphite",x,-232.75,FLOOR+86,64,1.5,11)
    sign("CONTROLS",x,-233.75,FLOOR+86,-90,6)
    for k in range(5):
        for side in (-1,1): box("desk_vent","graphite",x+side*44.5,-206,FLOOR+30+k*6,1,30,2)
    # The sloped panel overhangs the cabinet; raised cheeks at its sides and a rubber rail along the front edge.
    box("desk_riser","cladding",x,-186,-22,100,12,18)
    box("desk_panel","graphite",*desk_point(0,25,-2.5),50,94,5,rotation=tilt)
    for side in (-1,1): box("desk_cheek","cladding",*desk_point(side*48.5,25,0),54,3,9,rotation=tilt)
    cylinder("desk_rail","rubber",*desk_point(0,-1,-2),6,6,100,rotation=(90,0,0))
    # Joystick (the keeper's right hand, -x), three keys, the grip button, an emergency stop and indicator lamps.
    cylinder("stick_plate","graphite",*desk_point(-24,26,.5),20,20,1,rotation=tilt)
    cylinder("stick_boot","rubber",*out(2),14,14,4,rotation=tilt,motion="DeskStick")
    cylinder("stick_shaft","steel",*out(10),3,3,14,rotation=tilt,motion="DeskStick")
    prop("stick_knob","amber",out(19),(7.5,7.5,8.5),tilt,mesh="Sphere",motion="DeskStick")
    for u in (-8,-2,4): box("desk_key","rubber",*desk_point(u,12,.75),4.5,4.5,1.5,rotation=tilt)
    cylinder("button_ring","graphite",*desk_point(16,22,.75),15,15,1.5,rotation=tilt)
    cylinder("grip_button","lane",*desk_point(16,22,2.5),11,11,2.5,rotation=tilt)
    cylinder("grip_button_lit","go",*desk_point(16,22,2.55),11.6,11.6,2.9,rotation=tilt,motion="DeskGripLit")
    cylinder("estop_collar","hazard",*desk_point(36,34,.75),16,16,1.5,rotation=tilt)
    cylinder("estop_stem","graphite",*desk_point(36,34,3),5,5,4,rotation=tilt)
    prop("estop_head","oxide",desk_point(36,34,6.5),(11,11,6),tilt,mesh="Sphere")
    for u,mat in ((-34,"lamp"),(-26,"go"),(-18,"lamp")):
        cylinder("desk_lamp",mat,*desk_point(u,44,.6),3.5,3.5,1.2,rotation=tilt)
    # Screen hood on a riser behind the panel, its screen facing the keeper.
    box("desk_hood","cladding",x,-187.2,8.5,10,100,46,rotation=hood)
    box("desk_screen","display",x,-192.58,9.64,1,80,34,rotation=hood)
    # Stack light on the hood: green while the shift runs, amber in the morning and evening.
    sx,sy=x+42,-182.4
    cylinder("stack_pole","steel",sx,sy,38,3,3,16)
    cylinder("stack_collar","graphite",sx,sy,47,7.4,7.4,2)
    for k,mat in enumerate(("lane","amber","oxide")): cylinder("stack_lens",mat,sx,sy,51+6*k,7,7,6)
    cylinder("stack_cap","graphite",sx,sy,66.75,7.4,7.4,1.5)
    cylinder("stack_lit","go",sx,sy,51,7.6,7.6,6.4,motion="DeskGreenLit")
    cylinder("stack_lit","caution",sx,sy,57,7.6,7.6,6.4,motion="DeskAmberLit")
    # A rubber mat where the keeper stands, and a cable cover from the cabinet to the bench leg (both walked over).
    box("desk_mat","rubber",x,-292,FLOOR+.6,96,76,1.2)
    box("desk_cable","rubber",-230.5,-206,FLOOR+1.1,21,10,2.2)

def packing_line(box, cylinder, sign):
    """Two belts from the bench to the dock (play-test 5, stage 3), a box folder feeding the infeed belt, and the post
    terminal where the night's mail is read."""
    x0,x1=BELT_X
    xm,length=(x0+x1)/2,x1-x0
    for y in (BELT_OUT_Y,BELT_IN_Y): box("belt","rubber",xm,y,-1.5,length,52,3)
    north,middle,south=BELT_OUT_Y+29,(BELT_OUT_Y+BELT_IN_Y)/2,BELT_IN_Y-29
    for y in (north,middle,south): box("belt_rail","graphite",xm,y,-6,length,4,14)
    box("belt_bed","steel",xm,middle,-15,length-6,north-south,24)
    for y in (BELT_OUT_Y,BELT_IN_Y):
        for x in (x0+4,x1-4): cylinder("belt_drum","steel",x,y,-4,8,8,52,rotation=(0,0,90))
    for x in range(x0+30,x1,160):
        for y in (north-6,south+6): box("belt_leg","steel",x,y,-76,6,6,98)
        box("belt_brace","graphite",x,middle,-100,4,north-south-8,5)
    box("belt_stop","hazard",x1+3,BELT_OUT_Y,4,6,46,8)
    # The box folder: empties come out of its slot onto the infeed belt; flat cartons wait on top.
    box("box_folder","navy",x1+45,BELT_IN_Y,-42.5,90,72,165)
    box("folder_slot","graphite",x1+1,BELT_IN_Y,14,4,56,30)
    box("folder_lamp","go",x1+1,BELT_IN_Y+28,34,4,8,6)
    for k in range(4): box("flat_carton","kraft" if k%2 else "carton",x1+45,BELT_IN_Y,40+1.5+k*3,84,62,3)
    # The post terminal: a kiosk with a screen facing west, a header with its name, and a tray for the mail.
    tx,ty=TERMINAL
    box("terminal_plinth","graphite",tx,ty,FLOOR+4,50,50,8)
    box("terminal_column","steel",tx,ty,FLOOR+54,18,18,92)
    box("terminal_head","navy",tx,ty,FLOOR+120,40,64,40)
    box("terminal_screen","display",tx-20.5,ty,FLOOR+122,1,52,30)
    box("terminal_header","navy",tx,ty,FLOOR+152,30,64,24)
    sign("POST",tx-15.5,ty,FLOOR+147,180,11)
    box("mail_tray","kraft",tx-26,ty+18,FLOOR+101,12,22,4)

# Play-test 5, stage 4: the hall's arm lines (docs/12 §14, §23). Each line's belt indexes one pitch a cycle; an arm
# stands beside it at every ARM_EVERY pitches on a plinth and pedestal, a bin of raw toys behind the first, paint drums
# behind the middle ones and a tote behind the last. ARoboCellLines (RoboCellLines.cpp) builds the arms and the toys at
# runtime and runs them through the shift once a story beat has woken the line (Core storyWorld "line_east" etc.);
# until then the line is dark. Its lamps and stack light are the Line<Name>Lit/GoLit/IdleLit motions.
LINE_PITCH, ARM_EVERY = 70, 4
LINE_TOP = -45                 # the lines' belt tops, 80 cm above the floor
ARM_REACH = (85, 175)          # from a belt's centre line to its arms' axes, and to the bins behind them
ARM_TOP = -55                  # the arms' pedestal tops; the turret and links sit on them
LINES = {"East": (700,250,4), "West": (-1800,-60,3)}   # first station x, belt y, arms (north of the belt)
# Line 3, the stacker: a belt from a hatch in the south wall brings cartons to a big arm that stacks them on a pallet.
STACKER_X, STACKER_Y = 560, (-1381,-1021)   # the belt's centre line, from the hatch to its end stop
STACKER_ARM, STACKER_PALLET = (700,-1060), (700,-1210)
STACKER_TOP = -35              # the stacker's pedestal top
LINE_LAMPS = {"East": [(900,140),(1350,250)], "West": [(-1800,-60),(-1350,-60)], "South": [(450,-1130),(900,-1130)]}

def line_belt(box, cylinder, a, b, at, along_x=True):
    """A line's belt from a to b along x (or y) with its centre line at `at`: rubber over a bed between two rails, end
    drums, legs and braces."""
    mid,length=(a+b)/2,b-a
    def place(u,v,z,su,sv,sz,name,mat,**kw):   # u along the belt, v across it
        if along_x: box(name,mat,u,v,z,su,sv,sz,**kw)
        else: box(name,mat,v,u,z,sv,su,sz,**kw)
    place(mid,at,LINE_TOP-1.5,length,50,3,"line_belt","rubber")
    for s in (-1,1): place(mid,at+s*27,LINE_TOP-5,length,4,12,"line_rail","graphite")
    place(mid,at,LINE_TOP-15,length-6,50,24,"line_bed","steel")
    for u in (a+4,b-4):
        if along_x: cylinder("line_drum","steel",u,at,LINE_TOP-4,8,8,50,rotation=(0,0,90))
        else: cylinder("line_drum","steel",at,u,LINE_TOP-4,8,8,50,rotation=(90,0,0))
    for u in range(int(a)+30,int(b),160):
        for s in (-1,1): place(u,at+s*21,(FLOOR+LINE_TOP-27)/2,6,6,LINE_TOP-27-FLOOR,"line_leg","steel")
        place(u,at,FLOOR+20,4,36,5,"line_brace","graphite")

def line_cabinet(box, cylinder, sign, name, number, x, y):
    """A line's control cabinet with its stack light (green while it runs, amber while it waits) and its name."""
    box("line_cabinet","cladding",x,y,FLOOR+60,50,60,120)
    box("line_cabinet_door","steel",x,y-30.75,FLOOR+56,40,1.5,90)
    box("line_nameplate","graphite",x,y-30.25,FLOOR+108,40,.5,10)
    sign("LINE  "+str(number),x,y-31,FLOOR+108,-90,6)
    cylinder("stack_pole","steel",x,y,FLOOR+130,3,3,20)
    cylinder("stack_collar","graphite",x,y,FLOOR+141,7.4,7.4,2)
    for k,mat in enumerate(("lane","amber","oxide")): cylinder("stack_lens",mat,x,y,FLOOR+145+6*k,7,7,6)
    cylinder("stack_cap","graphite",x,y,FLOOR+160.75,7.4,7.4,1.5)
    cylinder("stack_lit","go",x,y,FLOOR+145,7.6,7.6,6.4,motion="Line"+name+"GoLit")
    cylinder("stack_lit","caution",x,y,FLOOR+151,7.6,7.6,6.4,motion="Line"+name+"IdleLit")

def line_lamp(box, cylinder, name, x, y):
    """A task lamp over a line, hung across it from the roof truss at x; it lights when the line wakes."""
    box("line_lamp","graphite",x,y,334,26,120,8)
    box("line_lamp_glow","lamp",x,y,329.5,20,110,1,motion="Line"+name+"Lit")
    for d in (-40,40): cylinder("line_lamp_rod","steel",x,y+d,(338+593)/2,2,2,593-338)

def arm_lines(box, cylinder, prop, sign, pallet):
    for number,(name,(x0,y,arms)) in enumerate(LINES.items(),start=1):
        stations=[x0+i*ARM_EVERY*LINE_PITCH for i in range(arms)]
        a,b=stations[0]-90,stations[-1]+90
        line_belt(box,cylinder,a,b,y)
        for i,x in enumerate(stations):
            box("line_tab","hazard",x,y-29.5,LINE_TOP-6,10,1,10)   # the station mark on the south rail
            ay,by=y+ARM_REACH[0],y+ARM_REACH[1]
            box("arm_plinth","graphite",x,ay,FLOOR+5,64,64,10)
            cylinder("arm_pedestal","amber",x,ay,(FLOOR+10+ARM_TOP)/2,40,40,ARM_TOP-FLOOR-10)
            cylinder("arm_collar","graphite",x,ay,ARM_TOP-6,46,46,6)
            if i==0 or i==arms-1:   # raw toys in, finished toys out
                box("line_bin","navy" if i==0 else "lane",x,by,FLOOR+25,56,56,50)
                box("line_bin_opening","graphite",x,by,FLOOR+50.5,48,48,2)
            else:
                cylinder("paint_drum","oxide" if i%2 else "navy",x,by,FLOOR+33,44,44,66)
                cylinder("paint_lid","graphite",x,by,FLOOR+67.5,46,46,3)
        line_cabinet(box,cylinder,sign,name,number,a-55,y+40)
        for lx,ly in LINE_LAMPS[name]: line_lamp(box,cylinder,name,lx,ly)
    # Line 3: the stacker. Cartons come in through a strip curtain in the south wall.
    bx,(y0,y1)=STACKER_X,STACKER_Y
    line_belt(box,cylinder,y0,y1,bx,along_x=False)
    box("belt_stop","hazard",bx,y1+3,LINE_TOP+4,46,6,8)
    box("hatch_back","rubber",bx,-1386,LINE_TOP+18,70,2,50)
    for dx,w in ((-37,4),(37,4)): box("hatch_frame","graphite",bx+dx,-1385,LINE_TOP+18,w,4,58)
    for dz in (-27,27): box("hatch_frame","graphite",bx,-1385,LINE_TOP+18+dz,78,4,4)
    for k in range(7): box("hatch_strip","rubber",bx-30+k*10,-1383.5,LINE_TOP+18,8,1,46)
    ax,ay=STACKER_ARM
    box("arm_plinth","graphite",ax,ay,FLOOR+5,80,80,10)
    cylinder("arm_pedestal","amber",ax,ay,(FLOOR+10+STACKER_TOP)/2,52,52,STACKER_TOP-FLOOR-10)
    cylinder("arm_collar","graphite",ax,ay,STACKER_TOP-6,58,58,6)
    pallet(*STACKER_PALLET,FLOOR)
    for k in range(4): pallet(880,-1220,FLOOR+16*k)   # empty pallets for the stacker
    line_cabinet(box,cylinder,sign,"South",3,440,-1060)
    for lx,ly in LINE_LAMPS["South"]: line_lamp(box,cylinder,"South",lx,ly)

# Outside the fence (play-test 5, stage 4): land to the horizon, fields and hedges, tree belts, a village to the west
# with lit windows, a farm and a water tower to the north, a railway embankment the lorry's road passes under (it comes
# and goes in the dark of the bridge), poles along the road and hills all round. Seen, never reached.
LAND = 60000
BANK_X = 6900                 # the embankment's crown; the lorry appears and vanishes under its bridge (ROAD_END)

def ground_top(x, y):
    if SITE[0]-50<=x<=SITE[1]+50 and abs(y)<=SITE[2]+50: return FLOOR-2.5
    if 4100<=x<=ROAD_END and abs(y)<=3000: return FLOOR-.5
    return FLOOR-3

def countryside(box, cylinder, prop, span):
    import random
    rng=random.Random(1957)
    top=FLOOR-3
    R,W,N,E=LAND,SITE[0]-50,SITE[2]+50,SITE[1]+50
    for (x0,x1,y0,y1) in [(-R,W,-R,R),(W,4100,N,R),(W,4100,-R,-N),(4100,R,3000,R),(4100,R,-R,-3000),(ROAD_END,R,-3000,3000)]:
        box("out_land","meadow",(x0+x1)/2,(y0+y1)/2,top-10,x1-x0,y1-y0,20)
    # The road runs on under the bridge to the horizon.
    box("road","rubber",(ROAD_END+R)/2,TRUCK_DOCK[1],(top+FLOOR+.12)/2,R-ROAD_END,520,FLOOR+.12-top)
    for x in range(ROAD_END+300,20000,400): box("road_line","ivory",x,TRUCK_DOCK[1],FLOOR+.17,160,10,.1)
    # The railway embankment and its bridge.
    for y0,y1 in ((460,R),(-R,-460)):
        cylinder("out_bank","meadow",BANK_X,(y0+y1)/2,FLOOR-200,1400,1400,y1-y0,rotation=(0,0,90))
    for y in (-440,440): box("out_abutment","concrete",BANK_X,y,(top+FLOOR+420)/2,1360,40,FLOOR+420-top)
    box("out_bridge","girder",BANK_X,0,FLOOR+460,1340,960,80)
    box("out_ballast","seam",BANK_X,0,FLOOR+499,260,2*R,8)
    for dx in (-72,72): box("out_rail","steel",BANK_X+dx,0,FLOOR+506,7,2*R,6)
    # Fields and hedges: patches north, south and west, between the tree belts and the far land.
    hedges=set()
    def field(x0,x1,y0,y1):
        mat=rng.choice(("field","crop","meadow_dark"))
        box("out_field",mat,(x0+x1)/2,(y0+y1)/2,top+.2,x1-x0-2,y1-y0-2,.4)
        for y in (y0,y1):
            if (x0,y) not in hedges: hedges.add((x0,y)); box("out_hedge","foliage",(x0+x1)/2,y,top+55,x1-x0+80,80,110)
    for i,x in enumerate(range(-9000,4000,2600)):
        for y0 in (4500,7200):
            field(x,x+2600,y0,y0+2700); field(x,x+2600,-y0-2700,-y0)
    # Trees: a belt round the fence (none across the road), more in the fields.
    trees=[]
    def tree(x,y):
        # Clumps with clearings between them, so the farm, the village and the hills show through (first stage 4
        # shots: a belt of trees right outside the fence was a dark wall).
        if math.sin(x/1700+1.3)+math.cos(y/1300)+math.sin((x+y)/2300)<.35: return
        if any((x-u)**2+(y-v)**2<300**2 for u,v in trees): return
        if x>SITE[1] and abs(y-TRUCK_DOCK[1])<800: return     # the road
        if 4200<x<5200: return                                 # the town's blocks
        if BANK_X-900<x<BANK_X+900: return                     # the embankment
        trees.append((x,y))
        g,s=ground_top(x,y),rng.uniform(.8,1.25)
        h=rng.uniform(190,260)*s
        cylinder("out_trunk","bark",x,y,g+h/2,22*s,22*s,h)
        if rng.random()<.55:
            prop("out_crown","foliage",(x,y,g+h+70*s),(320*s,320*s,270*s),mesh="Sphere")
            prop("out_crown","foliage",(x+50*s,y-40*s,g+h+170*s),(220*s,220*s,200*s),mesh="Sphere")
        else:
            # The upper cone starts a third of the way up the lower one, where the lower is as wide as its base: no brim.
            prop("out_pine","pine",(x,y,g+h*.5+230*s),(280*s,280*s,460*s),mesh="Cone")
            prop("out_pine","pine",(x,y,g+h*.5+320*s),(190*s,190*s,320*s),mesh="Cone")
    for _ in range(520):
        side=rng.random()
        if side<.2: x,y=rng.uniform(W-2600,W-900),rng.uniform(-N-1200,N+1200)
        elif side<.4: x,y=rng.uniform(W-1500,E+2200),rng.uniform(N+900,N+2600)
        elif side<.6: x,y=rng.uniform(W-1500,E+2200),rng.uniform(-N-2600,-N-900)
        else: x,y=rng.uniform(-14000,16000),rng.choice((1,-1))*rng.uniform(4200,14000)
        tree(x,y)
    # The village west of the site, along a lane: lit windows face the factory.
    box("out_lane","seam",-7000,0,top+.2,500,9000,.4)
    def house(x,y,face):
        w,d,h=rng.choice((560,620,680)),rng.choice((760,840,900)),rng.choice((430,470,520))
        body=rng.choice(("ivory","cladding","brick","kraft"))
        box("out_house",body,x,y,top+h/2,w,d,h)
        s=(w+60)/math.sqrt(2)
        box("out_roof",rng.choice(("tile","graphite")),x,y,top+h,s,d+50,s,rotation=(45,0,0))
        box("out_chimney","brick",x-face*w*.2,y+d*.25,top+h+230,50,50,280)
        fx=x+face*(w/2+.5)
        box("out_door","wood",fx,y-d*.25,top+100,1,90,200)
        for z,ys in ((top+130,(y+d*.1,y+d*.32)),(top+h-130,(y-d*.3,y,y+d*.3))):
            for wy in ys:
                box("out_window","window" if rng.random()<.75 else "pane_dark",fx,wy,z,1,90,100)
        for gy in (-1,1):
            if rng.random()<.5: box("out_window","window" if rng.random()<.6 else "pane_dark",x,y+gy*(d/2+.5),top+h-130,90,1,90)
    for i,y in enumerate(range(-3600,3700,1200)):
        house(-6450,y+rng.uniform(-150,150),1)
        house(-7600,y+rng.uniform(-150,150)+500,1)
    for y in range(-4200,4300,1400):   # lamps along the lane: a warm head on a post, no light of their own
        cylinder("out_lamp_post","graphite",-6720,y,top+200,10,10,400)
        box("out_lamp_head","window",-6720,y,top+404,30,30,8)
    # The farm to the north: a barn and a silo; a water tower to the north-east.
    box("out_barn","oxide",-1500,9300,top+300,1500,900,600)
    box("out_roof","graphite",-1500,9300,top+600,1560,(900+80)/math.sqrt(2),(900+80)/math.sqrt(2),rotation=(0,0,45))
    for wx in (-1900,-1100): box("out_window","window",wx,9300-450.5,top+380,120,1,100)
    cylinder("out_silo","steel",-300,9400,top+600,420,420,1200)
    prop("out_silo_dome","steel",(-300,9400,top+1200),(430,430,260),mesh="Sphere")
    wx,wy=3200,5600
    for dx in (-220,220):
        for dy in (-220,220): cylinder("out_tower_leg","steel",wx+dx,wy+dy,top+800,24,24,1600)
    cylinder("out_tower_tank","girder",wx,wy,top+1800,700,700,420)
    prop("out_tower_roof","graphite",(wx,wy,top+2110),(740,740,220),mesh="Cone")
    box("out_beacon","caution",wx,wy,top+2224,16,16,10)
    # Poles along the road, wires between them (over the embankment).
    poles=[4500,6000]+list(range(8000,26000,2500))
    for x in poles:
        g=ground_top(x,-700)
        cylinder("out_pole","bark",x,-700,g+450,26,26,900)
        box("out_crossarm","bark",x,-700,g+880,14,180,12)
    for p,q in zip(poles,poles[1:]):
        for dy in (-80,0,80):
            gp,gq=ground_top(p,-700)+888,ground_top(q,-700)+888
            mid=((p+q)/2,-700+dy,(gp+gq)/2-90)
            span("out_wire","graphite",(p,-700+dy,gp),mid,2,2)
            span("out_wire","graphite",mid,(q,-700+dy,gq),2,2)
    # Hills all round, and a far blue range behind them.
    for k in range(18):
        a=math.radians(k*20+rng.uniform(-6,6)); d=rng.uniform(36000,44000)
        sx,sz=rng.uniform(20000,30000),rng.uniform(4500,9000)
        prop("out_hill","hill",(math.cos(a)*d,math.sin(a)*d,top-sz*.3),(sx,sx*rng.uniform(.6,1),sz),(0,math.degrees(a),0),mesh="Sphere")
    for k in range(12):
        a=math.radians(k*30+15+rng.uniform(-8,8)); d=rng.uniform(52000,57000)
        sx,sz=rng.uniform(26000,36000),rng.uniform(9000,15000)
        prop("out_range","range",(math.cos(a)*d,math.sin(a)*d,top-sz*.35),(sx,sx*.7,sz),(0,math.degrees(a),0),mesh="Sphere")

# The lines' lamps and stack lights, shown by ARoboCellLines (play-test 5, stage 4).
for _line in ("East","West","South"):
    for _lit in ("Lit","GoLit","IdleLit"): MOTIONS["Line"+_line+_lit]=((0,0,0),(0,0,0),0,0)

LAMP_POSTS = [(x,y) for y in (-1800,1800) for x in (-2600,-1000,600,2200)]+[(-2600,-600),(-2600,600)]

def site_lights():
    """Night lights outside the hall (play-test 5): (x, y, z, candelas, radius) for the lamp posts, the yard masts
    and the staff door. Tools/create_factory.py places them in SL_Lighting; the Night theme scales them 2.4x. The door
    light hangs well out from the wall: at 50 cm it burnt the cladding white (first play-test 5 shot). About a lux where
    they land, like the hall's practicals: pools of light, not glare."""
    lights=[(x,y,280,8,1300) for x,y in LAMP_POSTS]
    # The masts beside the dock wall (x=2180, the wall at 2000) throw from 1.5 m further into the yard: at 1.8 m they
    # left a hot spot on the cladding (Game_Dock).
    lights+=[(x+150 if x<2500 else x,y,345,10,1600) for y in (-1250,1230) for x in (2180,2950,3650)]
    lights.append(((STAFF_DOOR[0]+STAFF_DOOR[1])/2,-1580,160,1.5,900))
    lights.append((COT[0]-10,COT[1]+140,FLOOR+95,.4,500))   # the lamp by the cot: 42 cm from the wall, so dim
    return lights

def boundary_runs():
    """Fence runs (x0,y0,x1,y1) around the site; the east side leaves the lorry's gate open."""
    w,e,n=SITE
    return [(w,-n,e,-n),(w,n,e,n),(w,-n,w,n),(e,-n,e,-GATE_HALF),(e,GATE_HALF,e,n)]

def recipe():
    batches, signs, obstacles = defaultdict(list), [], []
    def prop(name, material, pos, size, rotation=(0,0,0), mesh="Cube", motion=""):
        batches[name, material, mesh, motion].append((pos, size, rotation))
    def box(name, mat, x,y,z, sx,sy,sz, **kw):
        prop(name,mat,(x,y,z),(sx,sy,sz),**kw)
    def cylinder(name, mat, x,y,z, sx,sy,sz, **kw):
        box(name,mat,x,y,z,sx,sy,sz,mesh="Cylinder",**kw)
    def obstacle(x,y,z,sx,sy,sz):
        obstacles.append(((x-sx/2,y-sy/2,z-sz/2),(x+sx/2,y+sy/2,z+sz/2)))
    def span(name,mat,a,b,width,height,motion=""):
        dx,dy,dz=(b[i]-a[i] for i in range(3))
        length=math.sqrt(dx*dx+dy*dy+dz*dz)
        yaw=math.degrees(math.atan2(dy,dx))
        pitch=math.degrees(math.asin(dz/length))
        prop(name,mat,tuple((u+v)/2 for u,v in zip(a,b)),(length,width,height),(pitch,yaw,0),motion=motion)
    def sign(text,x,y,z,yaw,letter):
        signs.append((text,(x,y,z),yaw,letter))
    def pallet(x,y,z):
        for dy in (-36,0,36): box("pallet_runner","wood",x,y+dy,z+6,112,8,12)
        for dx in (-48,-24,0,24,48): box("pallet_slat","kraft",x+dx,y,z+14,19,96,4)
    def guard(x,y,z):
        cylinder("bollard","hazard",x,y,z+44,18,18,88)
        for h in (58,73): cylinder("bollard_band","graphite",x,y,z+h,19,19,6)
    # The live workcell has its own working surface and operator at the floor datum.
    box("hall_slab","concrete",0,0,FLOOR-9,4000,2800,18)
    for x in range(-1800,2000,300): box("floor_joint","seam",x,0,FLOOR+.1,1,2790,.18)
    for y in range(-1200,1400,300): box("floor_joint","seam",0,y,FLOOR+.1,3990,1,.18)
    for y in (-515,535):
        box("walkway","lane",0,y,FLOOR+.4,3930,104,.6)
        for dy in (-54,54): box("walkway_edge","ivory",0,y+dy,FLOOR+.55,3930,4,.6)
    for x in range(-1750,2000,280): box("lane_dash","hazard",x,-762,FLOOR+.5,130,7,1)
    for y in (-385,385): box("cell_border","hazard",0,y,FLOOR+.7,810,9,1)
    for x in (-405,405): box("cell_border","hazard",x,0,FLOOR+.7,9,775,1)
    # Back and side cladding. East wall has a drive-through dock; the south wall has the staff door (play-test 5).
    for side in (-1,1):
        y=side*1400
        if side>0:
            box("hall_wall","cladding",0,y,280,4020,15,810)
            box("wall_base","steel",0,y-side*9,-61,3980,4,126)
        else:
            lo,hi=STAFF_DOOR
            box("hall_wall","cladding",(-2010+lo)/2,y,280,lo+2010,15,810)
            box("hall_wall","cladding",(hi+2010)/2,y,280,2010-hi,15,810)
            box("hall_wall","cladding",(lo+hi)/2,y,397.5,hi-lo,15,575)
            box("wall_base","steel",(-1990+lo)/2,y-side*9,-61,lo+1990,4,126)
            box("wall_base","steel",(hi+1990)/2,y-side*9,-61,1990-hi,4,126)
        for x in range(-1950,2000,100):
            if side<0 and STAFF_DOOR[0]-5<x<STAFF_DOOR[1]+5: continue
            box("cladding_rib","ivory",x,y-side*10,282,3,6,802)
        for x in range(-1800,2000,450):
            box("window_frame","graphite",x,y-side*14,431,350,8,120)
            for k in range(5): box("clerestory","glass",x-137+k*69,y-side*20,431,64,4,106)
    box("west_wall","cladding",-2000,0,280,16,2800,810)
    # Staff door: jambs inside the opening, a head trim, the door standing open outward, a step and a lamp outside.
    lo,hi=STAFF_DOOR
    for x in (lo+5,hi-5): box("door_jamb","graphite",x,-1400,FLOOR+113.5,10,24,227)
    box("door_head","graphite",(lo+hi)/2,-1400,FLOOR+231,hi-lo,24,8)
    box("staff_door","oxide",lo+12,-1487,FLOOR+115,5,150,225)
    box("door_step","concrete",(lo+hi)/2,-1463.5,FLOOR-11.5,hi-lo+80,112,23)
    box("door_lamp","lamp",(lo+hi)/2,-1412.5,FLOOR+265,44,10,8)
    sign("MERIDIAN  WORKS   /   STAFF",(lo+hi)/2,-1409.5,FLOOR+290,-90,14)
    # The grounds around the hall, and the site boundary: a fence the keeper cannot cross. Only the lorry passes the
    # east gate (an invisible wall stops the keeper there too; Tools/create_factory.py).
    box("grounds","leaf",(SITE[0]+SITE[1])/2,0,FLOOR-14,SITE[1]-SITE[0]+100,2*SITE[2]+100,23)
    posts=set()
    for x0,y0,x1,y1 in boundary_runs():
        horizontal=y0==y1
        length=abs(x1-x0) if horizontal else abs(y1-y0)
        steps=max(1,round(length/300))
        for k in range(steps+1):
            t=k/steps
            at=(round(x0+(x1-x0)*t,1),round(y0+(y1-y0)*t,1))
            if at in posts: continue
            posts.add(at)
            box("boundary_post","graphite",at[0],at[1],FLOOR-2.5+91,10,10,182)
        for h in (28,96,164):
            box("boundary_rail","steel",(x0+x1)/2,(y0+y1)/2,FLOOR-2.5+h,length if horizontal else 4,4 if horizontal else length,5)
    for y in (-GATE_HALF,GATE_HALF): box("gate_post","hazard",SITE[1],y,FLOOR-2.5+110,18,18,220)
    # The gate leaf (play-test 5, stage 3) runs on wheels just outside the fence line and slides north to open.
    gx,leaf=SITE[1]+15,2*GATE_HALF+20
    for h in (14,92,170): box("gate_rail","steel",gx,0,FLOOR+h,4,leaf-4,5,motion="Gate")
    for y in range(-GATE_HALF+40,GATE_HALF,70): box("gate_bar","graphite",gx,y,FLOOR+92,3,3,156,motion="Gate")
    for y in (-leaf/2+4,leaf/2-4): box("gate_stile","hazard",gx,y,FLOOR+92,6,8,166,motion="Gate")
    for y in (-leaf/2+40,leaf/2-40): cylinder("gate_wheel","rubber",gx,y,FLOOR+7.5,16,16,6,rotation=(90,0,0),motion="Gate")
    for x,y in LAMP_POSTS:
        cylinder("lamp_post","steel",x,y,FLOOR-2.5+210,12,12,420)
        box("lamp_head","graphite",x,y,FLOOR-2.5+425,56,26,10)
        box("lamp_glow","lamp",x,y,FLOOR-2.5+418.5,44,18,3)
    for y,s in ((-925,950),(930,940)):
        box("dock_wall","cladding",2000,y,280,20,s,810)
    box("dock_header","girder",2000,0,530,26,930,305)
    for x in range(-1800,2000,450):
        for y in (-1330,1330):
            box("column_web","girder",x,y,276,20,35,802)
            for dx in (-13,13): box("column_flange","steel",x+dx,y,275,7,52,800)
            obstacle(x,y,276,34,52,802)
            guard(x-32,y-math.copysign(43,y),FLOOR)
        for z in (600,690): box("truss_chord","girder",x,0,z,22,2700,14)
        for i in range(10):
            y=-1350+i*270
            span("truss_web","steel",(x,y,600 if i%2==0 else 690),(x,y+270,690 if i%2==0 else 600),10,10)
        for y in (-920,-240,480,1150):
            box("luminaire_body","graphite",x,y,568,110,20,10)
            box("tube","lamp",x,y,562,98,16,3)
            for dy in (-6,6): cylinder("lamp_hanger","steel",x,y+dy,583,2,2,20)
    for y in (-1110,-280,720,1210):
        box("roof_panel","cladding",0,y,704,4020,410,14)
    for y in (-700,210):
        box("skylight","glass",0,y,712,4000,360,8)
        for x in range(-1850,2000,190): box("glazing_bar","steel",x,y,704,7,358,12)
    # Wire-mesh guard has open operator access at the southwest corner and a feed aperture.
    for x in (-375,-225,-75,75,225,375):
        for y in (-345,345):
            if y<0 and x<0: continue
            box("fence_post","hazard",x,y,FLOOR+83,8,8,166)
            obstacle(x,y,FLOOR+83,8,8,166)
    def fence(x,y,length,along_x):
        sx,sy=(length,4) if along_x else (4,length)
        for h in (16,145): box("fence_rail","graphite",x,y,FLOOR+h,sx,sy,5)
        for h in range(28,145,15): box("weld_mesh","steel",x,y,FLOOR+h,sx,sy,1)
        for j in range(-int(length/2),int(length/2)+1,16):
            box("weld_mesh","steel",x+j*along_x,y+j*(not along_x),FLOOR+80,1.5,1.5,127)
        obstacle(x,y,FLOOR+80,sx,sy,154)
    # The east side leaves a gap (y -180..-40) for the packing line's belts (play-test 5, stage 3).
    fence(0,345,750,True); fence(225,-345,300,True); fence(375,-260,160,False); fence(375,150,380,False)
    # Storage racks, wrap bands and labelled cartons.
    for x in (-1120,-1530):
        for y in (-780,-1100):
            for dx in (-150,150):
                for dy in (-56,56): box("rack_upright","navy",x+dx,y+dy,FLOOR+170,9,10,340)
            for tier in range(3):
                z=FLOOR+12+tier*111
                for dy in (-54,54): box("rack_beam","oxide",x,y+dy,z,306,8,15)
                box("rack_deck","steel",x,y,z+4.5,298,103,5)
                for j in range(3):
                    px=x+(j-1)*93
                    box("carton","carton" if (tier+j)%2 else "kraft",px,y,z+46.5,82,84,78)
                    box("packing_tape","ivory",px,y-42.5,z+47,6,1,76)
            obstacle(x,y,FLOOR+167,310,120,334)
    # Drums on pallets by the dock (moved from the south bay for the stacker, play-test 5 stage 4).
    for x in (1460,1660):
        pallet(x,-1180,FLOOR)
        for dx in (-27,27): cylinder("steel_drum","navy",x+dx,-1180,FLOOR+65.5,49,49,98)
    # Satellite workstations with articulated links, bins and signage.
    for n,(x,y) in enumerate(((-900,60),(850,810),(1220,-900)),start=2):
        box("station_plinth","graphite",x,y,FLOOR+14,240,185,28)
        box("station_base","steel",x,y,FLOOR+60,180,120,65)
        cylinder("robot_pedestal","amber",x,y,FLOOR+109,67,67,39)
        points=[(0,0,0),(15,0,95),(104,0,57),(138,0,32)]
        for a,b in zip(points,points[1:]): span("robot_link","amber",a,b,26,25,motion="Arm"+str(n))
        for px,py,pz in points: prop("joint_cap","graphite",(px,py,pz),(35,35,35),mesh="Sphere",motion="Arm"+str(n))
        box("station_panel","navy",x,y-86,FLOOR+99,210,4,48)
        for dx in (-95,95): box("panel_post","graphite",x+dx,y-86,FLOOR+51.5,5,5,47)
        sign("CELL  0"+str(n),x,y-89,FLOOR+102,-90,22)
    # Mezzanine office overlooks the live arm; transparent front with mullions.
    x,y=-1000,1020
    box("mezzanine","graphite",x,y,156,700,490,20)
    for dx in (-325,325):
        for dy in (-225,225): box("mezz_support","girder",x+dx,y+dy,18,22,22,286)
    box("office_back","ivory",x,y+231,290,690,15,246)
    box("office_roof","steel",x,y,425,710,486,16)
    for dx in (-300,-200,-100,0,100,200,300):
        box("office_mullion","navy",x+dx,y-230,291,6,8,252)
        if dx<300: box("office_glass","pane",x+dx+50,y-230,291,94,3,244)
    for dx in (-210,0,210):
        box("desk","wood",x+dx,y+80,239,160,76,9)
        for off in (-62,62): box("desk_leg","steel",x+dx+off,y+80,200.5,7,60,68)
        box("monitor_case","graphite",x+dx,y+83,272,95,7,55)
        box("monitor_display","screen",x+dx,y+78,272,87,2,46)
    # 150 cm wide so a 35 cm-radius navigation agent keeps a usable strip after Recast erosion.
    for i in range(16): box("stair","steel",-1815+i*31,815,FLOOR+8+i*18,32,150,12)
    for dy in (-78,78): span("stair_stringer","girder",(-1838,815+dy,FLOOR+6),(-1338,815+dy,150),6,30)
    # The lorry: cargo body, cab, tyres, lights. Its parts are local to its centre (MOTIONS "Truck"), cab toward +x;
    # at rest it stands backed up to the dock door.
    for name,mat,pos,size in [
        ("cargo_body","ivory",(-95,0,45),(530,215,215)),
        ("trailer_frame","graphite",(-95,0,-78),(560,204,18)),
        ("tractor_cab","oxide",(275,0,1),(156,210,181)),
        ("cab_glass","navy",(330,0,52),(50,198,58)),
        ("cab_bumper","steel",(358,0,-65),(13,220,19)),
        ("fifth_wheel","graphite",(205,0,-78),(44,120,18)),
        ("headlight","lamp",(354,-75,-30),(3,24,12)), ("headlight","lamp",(354,75,-30),(3,24,12)),
        ("tail_light","oxide",(-361,-90,-55),(3,20,8)), ("tail_light","oxide",(-361,90,-55),(3,20,8))]:
        prop(name,mat,pos,size,motion="Truck")
    for x in (-285,-215,120,295):
        for y in (-108,108):
            cylinder("tyre","rubber",x,y,-85.5,80,80,26,rotation=(0,0,90),motion="Truck")
            cylinder("wheel_hub","steel",x,y+(-15 if y<0 else 15),-85.5,34,34,6,rotation=(0,0,90),motion="Truck")
    box("yard","concrete",3050,0,FLOOR-12,2100,3400,23)
    box("verge","leaf",(4100+ROAD_END)/2,0,FLOOR-12,ROAD_END-4100,6000,23)
    # The lorry's road, from the gate to the edge of the world (play-test 5, stage 3).
    box("road","rubber",(4100+ROAD_END)/2,TRUCK_DOCK[1],FLOOR-.18,ROAD_END-4100,520,.6)
    for x in range(4300,ROAD_END-100,400): box("road_line","ivory",x,TRUCK_DOCK[1],FLOOR+.17,160,10,.1)
    for j in range(12):
        x=4400+(j%3)*290; y=-2700+j*490
        if abs(y)<500: continue   # the road runs through here
        h=230+(j*71)%460
        box("skyline","skyline",x,y,FLOOR+h/2,290,380,h)
    for y in (-1250,1230):
        for x in (2180,2950,3650):
            cylinder("light_mast","steel",x,y,FLOOR+245,13,13,490)
            box("yard_light","lamp",x,y,364,66,35,6)
    # Crane bridge, trolley and suspended hook.
    # The bridge rides on runway beams carried by the end columns.
    box("crane_bridge","amber",0,0,521,3600,56,70,motion="Crane")
    for x in (-1800,1800): box("crane_runway","girder",x,0,471,50,2660,30)
    box("hoist","graphite",600,0,466,85,66,45,motion="Crane")
    cylinder("hoist_cable","steel",600,0,371,4,4,150,motion="Crane")
    prop("hook","amber",(600,0,289),(19,18,24),motion="Crane")
    box("station_board","navy",270,680,191,440,12,86)
    for dx in (-200,200): box("board_post","graphite",270+dx,680,11.5,8,8,273)
    sign("MERIDIAN   /   ASSEMBLY",270,672,198,-90,28)
    box("training_board","ivory",1090,1160,39,320,12,145)
    for dx in (-150,150): box("board_post","graphite",1090+dx,1160,-79.25,8,8,91.5)
    box("training_header","navy",1090,1152,89,311,3,35)
    sign("OPERATOR  ACADEMY",1090,1149,91,-90,15)
    # Steelwork, service equipment and work instructions give the cell a human scale.
    for y in (-1180,1150):
        for x in (-1370,-40,1310):
            box("fire_backplate","oxide",x,y,8,53,8,112)
            box("fire_post","graphite",x,y,-86.5,8,8,77)
            cylinder("extinguisher","oxide",x,y-11,-4,19,19,54)
            box("extinguisher_handle","graphite",x,y-11,25,13,10,4)
            sign("FIRE",x,y-5,48,-90,11)
    for x in (-1350,-450,450,1350):
        # 840 long so the end ducts clear the crane runways.
        cylinder("vent_spine","steel",x,1085,485,90,90,840,rotation=(0,90,90))
        for dx in (-300,0,300): cylinder("duct_hanger","steel",x+dx,1085,613.5,3,3,167)
        for dx in range(-300,301,150):
            cylinder("duct_clamp","graphite",x+dx,1085,485,95,95,4,rotation=(0,90,90))
    for y in (-1100,900):
        box("cable_tray","navy",0,y,470,3500,29,9)
        for x in range(-1500,1501,300):
            box("tray_hanger","steel",x,y,548,3,4,149)
    for n,(x,y) in enumerate(((-900,-550),(900,350))):
        cylinder("fan_motor","steel",x,y,484,43,43,49)
        cylinder("fan_rod","steel",x,y,551,5,5,85)
        for angle in (0,90):
            box("fan_blade","graphite",0,0,0,230,18,4,rotation=(0,angle,0),motion="Fan"+str(n))
    controls_desk(box,cylinder,prop,sign)
    packing_line(box,cylinder,sign)
    arm_lines(box,cylinder,prop,sign,pallet)
    countryside(box,cylinder,prop,span)
    wall_clock(box,cylinder)
    rest_corner(box,cylinder)
    for x in (205,300):
        box("tool_rack_leg","graphite",x,296,FLOOR+61,8,8,122)
    box("tool_board","navy",253,296,24,112,6,86)
    for i in range(6):
        x=209+i*17
        box("tool_grip","amber",x,289,19,5,7,25)
        cylinder("tool_shank","steel",x,289,43,3,3,24)
    box("feed_chute","girder",28,252,58,65,88,14,rotation=(-14,90,0))
    for x in (-6,62): box("chute_side","amber",x,252,67,4,90,16,rotation=(-14,90,0))
    box("chute_post","graphite",62,270,-37,6,6,176)
    for x in (1130,1215,1300):
        for y in (760,820):
            box("tote","oxide",x,y,FLOOR+28.5,74,47,57)
            box("tote_opening","graphite",x,y,FLOOR+57.5,65,38,2)
    # The dock door closes to the floor in two panels (play-test 5, stage 3: the old single panel stopped 2.3 m
    # short); open, both rise into the header.
    box("dock_door","steel",1995,0,259,14,890,266,motion="DockDoor")
    for z in range(140,380,18): box("door_crease","graphite",1986.5,0,z,3,888,2,motion="DockDoor")
    box("dock_door","steel",1993,0,3,8,886,256,motion="DockDoorLow")
    for z in range(-110,125,18): box("door_crease","graphite",1987.5,0,z,3,884,2,motion="DockDoorLow")
    for y in (-475,475):
        box("dock_jamb","hazard",1985,y,75,35,32,400)
        for z in range(-90,260,56): box("jamb_stripe","graphite",1966,y,z,2,32,23)
    box("whiteboard","ivory",1090,1153,15,310,2,88)
    for a,b in [((998,1151,-12),(1021,1151,32)),((1021,1151,32),(1061,1151,14)),
                ((1061,1151,14),(1082,1151,-7))]:
        span("teaching_diagram","navy",a,b,4,5)
    for i in range(5):
        box("instruction_rule","steel",1140,1151,37-i*11,72-i*6,2,2)
    for i in range(160):
        x=2070+(i*117)%1650; y=-1400+(i*193)%2800; z=(i*145)%790
        box("rain_streak","glass",x,y,z,1.3,1.3,27,rotation=(6,0,0),motion="Rain")
    return batches, signs, obstacles
