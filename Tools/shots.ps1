# -Extra passes more engine flags to every shot (lighting experiments: -LampCd=, -HallGlow=).
param([string[]]$Camera,[switch]$Lab,[switch]$Motion,[switch]$Factory,[switch]$Game,[string[]]$Extra)
. "$PSScriptRoot/engine.ps1"
$labFlags=[ordered]@{
    Lab_Safety=@('-Auto','-Sim=0.75','-OperatorIn')
    Lab_Collision=@('-ManualHit','-Bounds','-Axes')
    Lab_Contact=@('-Contact')
    Lab_MapDetail=@('-MapDetail')
    Lab_Depth=@('-Depth')
    Lab_Pick=@('-PickView')
    Lab_Wire=@('-Wire')
    Lab_BackFaces=@('-BackFaces')
    Lab_Stereo=@('-Stereo')
    Lab_Actors=@('-Stress','-Submission=0')
    Lab_Instances=@('-Stress','-Submission=1')
    Lab_Merged=@('-Stress','-Submission=2')
}
$cellCameras=@('Cell_Orbit_Default','Cell_Top','Gripper_Cam')
$factoryMarks=@('Cell_Orbit_Default','Cell_Top','Gripper_Cam','Hall_Wide','ControlRoom_View','Dock_Exterior','Operator_FirstPerson_ZoneEdge','Night_Theme_Cell','Rain_Theme_Dock')
# Order No. 1 grab prototype (docs/12): flags per mark; all run on the factory map with -OrderNo1.
# -RitualAt pins the morning ritual clock, -PilotTo=<night>:<Morning|Shift|Evening> plays the scripted player to a moment,
# -ClockTo=<hour> lets the night run on to that time with no inputs, -ReadMail=<n> opens the post on letter n,
# -ShowCards keeps story cards on screen.
$gameFlags=[ordered]@{
    Game_Morning=@('-RitualAt=1.2','-ShowCards')
    Game_Night1=@('-GhostAt=3.6','-RitualAt=6')
    Game_Hover=@('-Pilot=115')
    Game_Carry=@('-Pilot=330')
    Game_Drop=@('-Pilot=420')
    Game_Letter=@('-Letter','-RitualAt=9','-NoHud')
    Game_Receipt=@('-PilotTo=1:Evening')
    Game_Board=@('-PilotTo=3:Morning','-RitualAt=1.5')
    Game_Dock=@('-PilotTo=3:Morning','-ClockTo=19.08','-NoHud')
    # Play-test 5: the keeper walking the hall toward the controls desk, outside the staff door, and the overhead view
    # with the crane parked; the desk close up while the pilot carries a toy. -Walk=x,y,yaw[,pitch[,boom]] stands the
    # keeper there (cm, degrees; boom is the camera distance).
    Game_Walk=@('-RitualAt=9','-Walk=-760,-820,38,-10')
    Game_Desk=@('-RitualAt=9','-Walk=-290,-330,95,-18')
    Game_Console=@('-Pilot=330','-Walk=-175,-335,92,-20,200')
    Game_Outside=@('-RitualAt=9','-Walk=-160,-2150,100,-6')
    Game_Top=@('-Pilot=330','-Top')
    # Stage 2, the clock: the hall clock, the hall at noon and the yard at dusk (-SkyAt pins the hour the sky, the wall
    # clock and the HUD show), and the cot by the west wall.
    Game_Clock=@('-RitualAt=9','-Walk=60,1150,55,24,200')
    Game_Noon=@('-RitualAt=9','-Walk=-760,-820,38,-10','-SkyAt=13')
    Game_Dusk=@('-RitualAt=9','-Walk=-160,-2150,180,4','-SkyAt=17.8')
    Game_Cot=@('-RitualAt=9','-Walk=-1860,-920,250,-24,260')
    # Stage 3, the lorry and the mail: the lorry through the east gate (-SkyAt poses it), the post terminal with the
    # night's letters, an order letter read there, and the packing line with a full box leaving the bench.
    Game_Lorry=@('-RitualAt=9','-SkyAt=18.78','-Walk=3350,-950,48,-4,300')
    Game_Post=@('-ClockTo=19.05','-Walk=1520,-330,0,-30,300')
    Game_Mail=@('-ClockTo=19.05','-ReadMail=1','-Walk=1690,-330,0,-10,220')
    Game_Belt=@('-Pilot=2600','-Walk=650,-420,165,-25,450')
    # Stage 4, the rest of the factory: the east line working through night 1's shift (its first box woke it), the west
    # line and the stacker run for review (-LinesRun wakes and runs every line), and the countryside past the fence at
    # dusk, at night and at noon.
    Game_LineEast=@('-Pilot=2600','-Walk=560,30,35,-14,420')
    Game_LineWest=@('-Pilot=2600','-LinesRun','-Walk=-1450,-420,95,-16,380')
    Game_Stacker=@('-Pilot=2600','-LinesRun','-Walk=330,-800,-40,-16,360')
    Game_Country=@('-RitualAt=9','-SkyAt=18.4','-Walk=400,2550,90,2,320')
    Game_Village=@('-RitualAt=9','-SkyAt=21','-Walk=-3150,300,180,1,320')
    Game_Bridge=@('-RitualAt=9','-SkyAt=17.6','-Walk=3900,600,-10,3,320')
    Game_Fields=@('-RitualAt=9','-SkyAt=12','-Walk=-500,2550,100,6,320')
    # Gate 07: the teach pendant on night 3 (a carry program taught and playing) and the names on the badge and the arm.
    Game_Pendant=@('-PilotTo=3:Shift','-PilotTeach','-PilotThen=1500','-Names=Robin,Moth')
    Game_Badge=@('-ShowNaming=1','-NameDraft=Robin')
    Game_ArmName=@('-PilotTo=3:Shift','-Names=Robin,Moth','-ShowNaming=2')
    Game_Receipt3=@('-PilotTo=3:Evening','-PilotTeach','-Names=Robin,Moth')
}
$marks=if ($Game) { $gameFlags.Keys } elseif ($Factory) { $factoryMarks } elseif ($Motion) { 'Motion_Profile','Guard_Station','Worker_Traffic','Conveyor_Feed','Grasp_Cone','Teach_Ghost','Program_Puzzle' } elseif ($Lab) { $labFlags.Keys } else { $cellCameras }
if (!$Camera) { $Camera=@($marks) }
$gate=if ($Game) { 'GATE-07' } elseif ($Factory) { 'GATE-06' } elseif ($Motion) { 'GATE-05' } elseif ($Lab) { 'GATE-04' } else { 'GATE-03' }
foreach ($mark in $Camera) {
    if ($mark -notin $marks) { throw "Unknown $gate screenshot mark $mark" }
    $output="$Repo/docs/reviews/$gate/$mark.png"
    $start=[DateTime]::UtcNow
    $map=if ($Factory -or $Game) { '/Game/RoboCell/Maps/L_Factory_Persistent' } else { '/Game/RoboCell/Maps/L_TestCell' }
    $argsForShot=@($Project,$map,'-game','-unattended','-nosplash','-nosound','-windowed','-RenderOffscreen','-d3d11','-ResX=1280','-ResY=720',"-RoboCellShot=$mark","-Cam=$(if ($mark -in 'Rain_Theme_Dock','Game_Dock') { 'Dock_Exterior' } else { $mark })","-abslog=$Repo/Saved/Logs/Shot-$mark.log")
    if ($Game) { $argsForShot+=@('-GameShot','-OrderNo1','-Theme=Night')+$gameFlags[$mark] }
    elseif ($Factory) {
        $argsForShot+='-FactoryShot'
        if ($mark -eq 'Night_Theme_Cell') { $argsForShot+='-Theme=Night' }
        # Extra review mark: the dock camera under the Rain theme (streak movers only spawn for Rain).
        if ($mark -eq 'Rain_Theme_Dock') { $argsForShot+='-Theme=Rain' }
    } else { $argsForShot+='-Classic' }
    # The Enhanced factory feeds parts by conveyor, so the first pick happens later than on the Classic tray.
    if ($mark -eq 'Gripper_Cam') { $argsForShot+=@('-Auto',$(if ($Factory) { '-Sim=2.6' } else { '-Sim=0.75' })) }
    if ($Lab) { $argsForShot+=@('-Lab')+$labFlags[$mark] }
    if ($Motion) {
        $argsForShot+=@('-Lab','-EnhancedShot')
        if ($mark -eq 'Motion_Profile') { $argsForShot+=@('-Motion','-Auto','-Sim=0.75') }
        if ($mark -eq 'Program_Puzzle') { $argsForShot+='-ProgramPuzzle' }
        if ($mark -eq 'Grasp_Cone') { $argsForShot+=@('-PhysicalGrasp','-Auto','-Sim=1.2') }
        if ($mark -eq 'Guard_Station') { $argsForShot+='-GuardStation' }
        if ($mark -eq 'Conveyor_Feed') { $argsForShot+=@('-Feed','-Auto','-Sim=0.60') }
        if ($mark -eq 'Worker_Traffic') { $argsForShot+=@('-Traffic','-Sim=4.0') }
        if ($mark -eq 'Teach_Ghost') { $argsForShot+='-TeachGhost' }
    }
    if ($Extra) { $argsForShot+=$Extra }
    Invoke-Checked $Editor $argsForShot
    $png=Get-Item -LiteralPath $output
    if ($png.Length -lt 1000 -or $png.LastWriteTimeUtc -lt $start) { throw "No fresh screenshot for $mark" }
    Write-Host "$mark saved to $output"
}
