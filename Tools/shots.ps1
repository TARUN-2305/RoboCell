param([string[]]$Camera,[switch]$Lab,[switch]$Motion)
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
$marks=if ($Motion) { 'Motion_Profile','Guard_Station','Worker_Traffic','Conveyor_Feed','Grasp_Cone','Teach_Ghost','Program_Puzzle' } elseif ($Lab) { $labFlags.Keys } else { $cellCameras }
if (!$Camera) { $Camera=@($marks) }
$gate=if ($Motion) { 'GATE-05' } elseif ($Lab) { 'GATE-04' } else { 'GATE-03' }
foreach ($mark in $Camera) {
    if ($mark -notin $marks) { throw "Unknown $gate screenshot mark $mark" }
    $output="$Repo/docs/reviews/$gate/$mark.png"
    $start=[DateTime]::UtcNow
    $argsForShot=@($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-unattended','-nosplash','-nosound','-windowed','-RenderOffscreen','-Classic','-d3d11','-ResX=1280','-ResY=720',"-RoboCellShot=$mark","-Cam=$mark","-abslog=$Repo/Saved/Logs/Shot-$mark.log")
    if ($mark -eq 'Gripper_Cam') { $argsForShot+=@('-Auto','-Sim=0.75') }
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
