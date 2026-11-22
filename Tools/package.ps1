. "$PSScriptRoot/engine.ps1"
Invoke-Checked "$Engine/Build/BatchFiles/RunUAT.bat" @('BuildCookRun',"-project=$Project",'-platform=Win64','-clientconfig=Shipping','-build','-cook','-stage','-pak','-archive',"-archivedirectory=$Repo/Dist")
