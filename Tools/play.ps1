param([switch]$Game,[switch]$NewGame)
. "$PSScriptRoot/engine.ps1"
# -Game: the Order No. 1 grab prototype in the factory (docs/12); otherwise the Classic/Enhanced test cell.
if ($Game) {
    # The game continues from Saved/SaveGames/OrderNo1.json and saves as you play; -NewGame starts again (the old save
    # is kept as OrderNo1.previous.json).
    $flags=@($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-OrderNo1','-Theme=Night','-windowed','-d3d11','-ResX=1280','-ResY=720')
    if ($NewGame) { $flags+='-NewGame' }
    Invoke-Checked "$Engine/Binaries/Win64/UnrealEditor.exe" $flags
} else {
    Invoke-Checked "$Engine/Binaries/Win64/UnrealEditor.exe" @($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-windowed','-d3d11','-ResX=1280','-ResY=720')
}
