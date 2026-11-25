param([switch]$Game)
. "$PSScriptRoot/engine.ps1"
# -Game: the Order No. 1 grab prototype in the factory (docs/12); otherwise the Classic/Enhanced test cell.
if ($Game) {
    Invoke-Checked "$Engine/Binaries/Win64/UnrealEditor.exe" @($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-OrderNo1','-Theme=Night','-windowed','-d3d11','-ResX=1280','-ResY=720')
} else {
    Invoke-Checked "$Engine/Binaries/Win64/UnrealEditor.exe" @($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-windowed','-d3d11','-ResX=1280','-ResY=720')
}
