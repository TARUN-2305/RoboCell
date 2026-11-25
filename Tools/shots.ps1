param([string[]]$Camera,[switch]$Lab,[switch]$Motion,[switch]$Factory,[switch]$Game)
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
# -EveningAt pins the evening (the truck), -ShowCards keeps story cards on screen.
$gameFlags=[ordered]@{
    Game_Morning=@('-RitualAt=1.2','-ShowCards')
    Game_Night1=@('-GhostAt=3.6','-RitualAt=6')
    Game_Hover=@('-Pilot=115')
    Game_Carry=@('-Pilot=330')
    Game_Letter=@('-Letter','-RitualAt=9','-NoHud')
    Game_Receipt=@('-PilotTo=1:Evening')
    Game_Board=@('-PilotTo=3:Morning','-RitualAt=1.5')
    Game_Dock=@('-PilotTo=3:Evening','-EveningAt=6','-NoHud')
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
    Invoke-Checked $Editor $argsForShot
    $png=Get-Item -LiteralPath $output
    if ($png.Length -lt 1000 -or $png.LastWriteTimeUtc -lt $start) { throw "No fresh screenshot for $mark" }
    Write-Host "$mark saved to $output"
}
