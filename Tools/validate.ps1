. "$PSScriptRoot/engine.ps1"
# docs/09 static checks (Tools/validate/*.py), run with the engine's bundled Python so CI needs no extra install.
$Python="$Engine/Binaries/ThirdParty/Python3/Win64/python.exe"
$Output=& $Python -I "$Repo/Tools/validate/environment.py"
$Code=$LASTEXITCODE
$Output | ForEach-Object { Write-Host $_ }
if ($Code -ne 0 -or !($Output -match '^ROBOCELL_ENV_VALIDATE pass=1 ')) { throw "Environment validator failed (exit $Code)" }
