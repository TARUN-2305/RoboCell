. "$PSScriptRoot/engine.ps1"
$log="$Repo/Saved/Logs/FactoryBuilder.log"
Invoke-Checked $Editor @($Project,'-run=pythonscript',"-script=`"$Repo/Tools/create_factory.py`"",'-unattended','-NullRHI','-nosplash',"-abslog=$log")
if (!(Select-String -LiteralPath $log -SimpleMatch 'ROBOCELL_FACTORY_BUILT' -Quiet)) { throw "Factory build incomplete. See $log" }
