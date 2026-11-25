$ErrorActionPreference='Stop'
$Repo=(Resolve-Path "$PSScriptRoot/..").Path.Replace('\','/')
$EngineRoot=$env:UE_ROOT
if (!$EngineRoot) { $EngineRoot='C:\Program Files\Epic Games\UE_5.8' }
$Engine="$EngineRoot/Engine"
$Project="$Repo/RoboCell.uproject"
$Editor="$Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program exited $LASTEXITCODE" }
}
