. "$PSScriptRoot/engine.ps1"
Invoke-Checked "$Engine/Build/BatchFiles/Build.bat" @('RoboCellEditor','Win64','Development',"-Project=$Project",'-WaitMutex','-NoHotReload')
