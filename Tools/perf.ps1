# Frame timing on the target machine (docs/10): factory map, real D3D11 RHI, Low scalability, 1920x1080.
# Appends one row to docs/perf_log.md and fails if the budget (>= 30 fps average, Core step < 1 ms) is missed.
param([string]$Theme='Day',[int]$ResX=1920,[int]$ResY=1080)
. "$PSScriptRoot/engine.ps1"
$log="$Repo/Saved/Logs/Perf-$Theme.log"
# 'scalability 0' is saved into the user's GameUserSettings.ini; restore it so measuring Low never
# changes the settings later play sessions and screenshots start with.
$userSettings="$Repo/Saved/Config/WindowsEditor/GameUserSettings.ini"
$backup=if (Test-Path $userSettings) { Get-Content -Raw -LiteralPath $userSettings } else { $null }
try {
& $Editor @($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-RoboCellPerf','-unattended','-nosplash','-nosound','-windowed','-RenderOffscreen','-ForceRes','-d3d11',"-ResX=$ResX","-ResY=$ResY","-Theme=$Theme",'-ExecCmds=scalability 0',"-abslog=$log")
$exit=$LASTEXITCODE
} finally {
    if ($null -ne $backup) { Set-Content -LiteralPath $userSettings -Value $backup -NoNewline -Encoding utf8 }
    elseif (Test-Path $userSettings) { Remove-Item -LiteralPath $userSettings }
}
$line=Select-String -LiteralPath $log -Pattern 'ROBOCELL_PERF .*' | Select-Object -Last 1
if (!$line) { throw "No ROBOCELL_PERF result. See $log" }
$result=$line.Matches[0].Value
$book="$Repo/docs/perf_log.md"
if (!(Test-Path $book)) { Set-Content -LiteralPath $book -Encoding utf8 -Value "# Performance log`n`n| Date | Scene | Settings | Result |`n|---|---|---|---|" }
Add-Content -LiteralPath $book -Encoding utf8 -Value "| $(Get-Date -Format 'yyyy-MM-dd HH:mm') | L_Factory_Persistent, $Theme theme, Auto running | D3D11, scalability 0 (Low), ${ResX}x${ResY} | ``$result`` |"
Write-Host $result
if ($exit -ne 0) { throw "Performance budget missed: $result" }
