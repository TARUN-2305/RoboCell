param([ValidateSet('Cell_Orbit_Default','Cell_Top','Gripper_Cam')][string[]]$Camera=@('Cell_Orbit_Default','Cell_Top','Gripper_Cam'))
. "$PSScriptRoot/engine.ps1"
foreach ($mark in $Camera) {
    $output="$Repo/docs/reviews/GATE-03/$mark.png"
    $start=[DateTime]::UtcNow
    $argsForShot=@($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-unattended','-nosplash','-nosound','-windowed','-RenderOffscreen','-d3d11','-ResX=1280','-ResY=720',"-RoboCellShot=$mark","-Cam=$mark","-abslog=$Repo/Saved/Logs/Shot-$mark.log")
    if ($mark -eq 'Gripper_Cam') { $argsForShot+=@('-Auto','-Sim=0.75') }
    Invoke-Checked $Editor $argsForShot
    $png=Get-Item -LiteralPath $output
    if ($png.Length -lt 1000 -or $png.LastWriteTimeUtc -lt $start) { throw "No fresh screenshot for $mark" }
    Write-Host "$mark saved to $output"
}
