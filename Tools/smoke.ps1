. "$PSScriptRoot/engine.ps1"
$log="$Repo/Saved/Logs/CellSmoke.log"
Invoke-Checked $Editor @($Project,'-run=pythonscript',"-script=`"$Repo/Tools/create_cell.py`"",'-unattended','-NullRHI','-nosplash',"-abslog=$log")
if (!(Select-String -LiteralPath $log -SimpleMatch 'ROBOCELL_TEST_CELL_OPEN' -Quiet)) { throw 'Test cell did not open' }
# Order No. 1 DataAssets (Gate 07) from Tools/game_data.py; a no-op when the source is unchanged.
$gameLog="$Repo/Saved/Logs/GameData.log"
Invoke-Checked $Editor @($Project,'-run=pythonscript',"-script=`"$Repo/Tools/create_game.py`"",'-unattended','-NullRHI','-nosplash',"-abslog=$gameLog")
if (!(Select-String -LiteralPath $gameLog -Pattern 'ROBOCELL_GAME_DATA (written|unchanged)' -Quiet)) { throw "Order No. 1 data assets were not written. See $gameLog" }
$worldLog="$Repo/Saved/Logs/CellWorldCheck.log"
Invoke-Checked $Editor @($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-RoboCellWorldCheck','-Classic','-unattended','-NullRHI','-nosound','-nosplash',"-abslog=$worldLog")
$expected='ROBOCELL_WORLD_CHECK manual=1 ik=1 unreachable=1 grip=1 sorted=9 views=9 bins=3 collisions=0'
if (!(Select-String -LiteralPath $worldLog -SimpleMatch $expected -Quiet)) { throw "Workcell integration check failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_SAFETY_CHECK halt=1 resume=1 patrol=1 teach=1' -Quiet)) { throw "Safety and teach check failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_LIMITS_CHECK toggle=1' -Quiet)) { throw "Enhanced limit toggle failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_MOTION_CHECK pass=1' -Quiet)) { throw "Motion profile comparison failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_TEACH_CHECK edit=1 persist=1 ghost=1 playback=1' -Quiet)) { throw "Teach program check failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_TELEMETRY_CHECK pass=1' -Quiet)) { throw "Telemetry export check failed. See $worldLog" }
if (!(Select-String -LiteralPath $worldLog -SimpleMatch 'ROBOCELL_REPLAY_CHECK pass=1 matches=2' -Quiet)) { throw "Replay determinism check failed. See $worldLog" }

$dropLog="$Repo/Saved/Logs/CellChaosCheck.log"
Invoke-Checked $Editor @($Project,'/Game/RoboCell/Maps/L_TestCell','-game','-RoboCellDropCheck','-UseFixedTimeStep','-FPS=60','-unattended','-NullRHI','-nosound','-nosplash',"-abslog=$dropLog")
if (!(Select-String -LiteralPath $dropLog -SimpleMatch 'ROBOCELL_CHAOS_CHECK pass=1' -Quiet)) { throw "Physical drop check failed. See $dropLog" }

$factoryLog="$Repo/Saved/Logs/FactoryCheck.log"
Invoke-Checked $Editor @($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-RoboCellFactoryCheck','-unattended','-NullRHI','-nosound','-nosplash',"-abslog=$factoryLog")
if (!(Select-String -LiteralPath $factoryLog -SimpleMatch 'ROBOCELL_FACTORY_CHECK pass=1' -Quiet)) { throw "Factory environment check failed. See $factoryLog" }
# Order No. 1 grab prototype (docs/12): the scripted pilot packs two orders through the player's claw commands.
$workshopLog="$Repo/Saved/Logs/WorkshopCheck.log"
Invoke-Checked $Editor @($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-OrderNo1','-RoboCellWorkshopCheck','-unattended','-NullRHI','-nosound','-nosplash',"-abslog=$workshopLog")
if (!(Select-String -LiteralPath $workshopLog -SimpleMatch 'ROBOCELL_WORKSHOP_CHECK pass=1' -Quiet)) { throw "Order No. 1 workshop check failed. See $workshopLog" }
# Play-test 5: the walking keeper. Walls, the boundary fence, the lorry's gate, the bench and the desk stop it; the staff
# door lets it out; the controls desk takes over the view and gives it back. Needs Tools/characters.ps1 (the mannequin).
$keeperLog="$Repo/Saved/Logs/KeeperCheck.log"
Invoke-Checked $Editor @($Project,'/Game/RoboCell/Maps/L_Factory_Persistent','-game','-OrderNo1','-RoboCellKeeperCheck','-UseFixedTimeStep','-FPS=60','-unattended','-NullRHI','-nosound','-nosplash',"-abslog=$keeperLog")
if (!(Select-String -LiteralPath $keeperLog -SimpleMatch 'ROBOCELL_KEEPER_CHECK pass=1' -Quiet)) { throw "Keeper walk check failed. See $keeperLog" }
