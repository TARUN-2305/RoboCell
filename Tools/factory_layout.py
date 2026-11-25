"""Factory recipe. Dimensions and positions are centimetres in Unreal world space."""
import math
from collections import defaultdict

FLOOR = -125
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
}

# Children use local positions when their pivot is non-zero. All speeds are per second.
MOTIONS = {
    "Crane": ((0,0,0),(0,400,0),.13,0), "Truck": ((0,0,0),(320,0,0),.09,0),
    "DockDoor": ((0,0,0),(0,0,70),.09,0),
    "Fan0": ((-900,-550,457.5),(0,0,0),0,75), "Fan1": ((900,350,457.5),(0,0,0),0,82),
    "Arm2": ((-900,60,0),(0,0,0),.55,0), "Arm3": ((850,810,0),(0,0,0),.45,0),
    "Arm4": ((1220,-900,0),(0,0,0),.63,0), "Rain": ((0,0,0),(0,0,0),0,0),
}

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
    # Back and side cladding. East wall has a drive-through dock.
    for side in (-1,1):
        y=side*1400
        box("hall_wall","cladding",0,y,280,4020,15,810)
        box("wall_base","steel",0,y-side*9,-61,3980,4,126)
        for x in range(-1950,2000,100):
            box("cladding_rib","ivory",x,y-side*10,282,3,6,802)
        for x in range(-1800,2000,450):
            box("window_frame","graphite",x,y-side*14,431,350,8,120)
            for k in range(5): box("clerestory","glass",x-137+k*69,y-side*20,431,64,4,106)
    box("west_wall","cladding",-2000,0,280,16,2800,810)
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
    fence(0,345,750,True); fence(225,-345,300,True); fence(375,0,680,False)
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
    for x in (580,780,990):
        pallet(x,-985,FLOOR)
        for dx in (-27,27): cylinder("steel_drum","navy",x+dx,-985,FLOOR+65.5,49,49,98)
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
    # Loading dock truck with tyres, grille, latch hardware and roof marker lights.
    for name,mat,pos,size in [
        ("cargo_body","ivory",(2580,10,45),(530,215,215)),
        ("trailer_frame","graphite",(2580,10,-78),(560,204,18)),
        ("tractor_cab","oxide",(2950,10,1),(156,210,181)),
        ("cab_glass","navy",(3005,10,52),(50,198,58)),
        ("cab_bumper","steel",(3033,10,-65),(13,220,19)),
        ("fifth_wheel","graphite",(2880,10,-78),(44,120,18))]:
        prop(name,mat,pos,size,motion="Truck")
    for x in (2390,2460,2795,2970):
        for y in (-98,118):
            cylinder("tyre","rubber",x,y,-85.5,80,80,26,rotation=(0,0,90),motion="Truck")
            cylinder("wheel_hub","steel",x,y+(-15 if y<0 else 15),-85.5,34,34,6,rotation=(0,0,90),motion="Truck")
    box("yard","concrete",3050,0,FLOOR-12,2100,3400,23)
    box("verge","leaf",4700,0,FLOOR-12,1200,6000,23)
    for j in range(12):
        x=4400+(j%3)*290; y=-2700+j*490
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
    for i in range(4): pallet(1450+i*115,410,FLOOR)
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
    box("pendant_stand","steel",-285,-212,FLOOR+65,12,12,130)
    box("pendant_plate","amber",-285,-212,15,60,46,11,rotation=(12,0,0))
    box("pendant_screen","screen",-285,-212,23,39,28,3,rotation=(12,0,0))
    for x in (-300,-285,-270): cylinder("pendant_key","rubber",x,-229,22,6,6,3)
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
    # Tall enough that the top stays inside the header over the whole +-70 cm roll.
    box("dock_door","steel",1995,0,312.75,14,890,270.5,motion="DockDoor")
    for z in range(190,360,18): box("door_crease","graphite",1986,0,z,3,888,2,motion="DockDoor")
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
