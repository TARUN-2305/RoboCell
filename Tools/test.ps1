. "$PSScriptRoot/engine.ps1"
$report="$Repo/Saved/Automation/$([guid]::NewGuid())"
Invoke-Checked $Editor @($Project,'-unattended','-NullRHI','-nosplash','-WriteFSM','-ExecCmds=Automation RunTests RoboCell','-TestExit=Automation Test Queue Empty',"-ReportExportPath=$report")
$result=Get-Content -Raw -LiteralPath "$report/index.json" | ConvertFrom-Json
if ($result.failed -or $result.succeeded -lt 1 -or $result.notRun) { throw "Incomplete or failing automation report at $report" }
Write-Host "$($result.succeeded) passed. Report at $report"
