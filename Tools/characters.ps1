# The keeper's body (play-test 5): copies the UE5 mannequins (Manny, Quinn, their unarmed idle/walk/jog/jump animations,
# the ABP_Unarmed animation blueprint and foot IK rig) from the installed engine's template resources into
# Content/Characters/Mannequins. Built-in Engine content (AGENTS.md rule 9, docs/ASSET_LEDGER.md). The weapon, death and
# attack animations are left out; nothing the unarmed set uses refers to them. Re-running it only copies what changed.
. "$PSScriptRoot/engine.ps1"
$Source="$EngineRoot/Templates/TemplateResources/High/Characters/Content/Mannequins"
$Target="$Repo/Content/Characters/Mannequins"
if (!(Test-Path -LiteralPath $Source)) { throw "Engine template mannequins not found at $Source (set UE_ROOT)" }
$skip='\\Anims\\(Pistol|Rifle|Death)\\|\\Anims\\Unarmed\\Attack\\|\\MM_WallJump\.uasset$|\\MM_Dash\.uasset$'
$copied=0
Get-ChildItem -LiteralPath $Source -Recurse -File -Filter *.uasset | Where-Object { $_.FullName -notmatch $skip } | ForEach-Object {
    $relative=$_.FullName.Substring((Resolve-Path -LiteralPath $Source).Path.Length).TrimStart('\','/')
    $destination=Join-Path $Target $relative
    if ((Test-Path -LiteralPath $destination) -and (Get-Item -LiteralPath $destination).Length -eq $_.Length -and
        (Get-FileHash -LiteralPath $destination).Hash -eq (Get-FileHash -LiteralPath $_.FullName).Hash) { return }
    New-Item -ItemType Directory -Force (Split-Path $destination) | Out-Null
    Copy-Item -LiteralPath $_.FullName -Destination $destination -Force
    $copied++
}
$count=(Get-ChildItem -LiteralPath $Target -Recurse -File -Filter *.uasset).Count
Write-Host "ROBOCELL_CHARACTERS copied=$copied assets=$count"
if (!(Test-Path -LiteralPath "$Target/Anims/Unarmed/ABP_Unarmed.uasset") -or !(Test-Path -LiteralPath "$Target/Meshes/SKM_Manny_Simple.uasset")) {
    throw "Mannequin import is missing ABP_Unarmed or SKM_Manny_Simple"
}
