. "$PSScriptRoot/engine.ps1"
$log="$Repo/Saved/Logs/CellSmoke.log"
Invoke-Checked $Editor @($Project,'-run=pythonscript',"-script=`"$Repo/Tools/create_cell.py`"",'-unattended','-NullRHI','-nosplash',"-abslog=$log")
if (!(Select-String -LiteralPath $log -SimpleMatch 'ROBOCELL_TEST_CELL_OPEN' -Quiet)) { throw 'Test cell did not open' }
