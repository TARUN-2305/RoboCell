. "$PSScriptRoot/engine.ps1"
Invoke-Checked "$Engine/Binaries/Win64/UnrealEditor.exe" @($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-windowed','-d3d11','-ResX=1280','-ResY=720')
