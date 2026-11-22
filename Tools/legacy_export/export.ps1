param([string]$UE = $env:UE_ROOT)
$ErrorActionPreference='Stop'
if (!$UE) { $UE='C:\Program Files\Epic Games\UE_5.8' }
Push-Location "$PSScriptRoot/../.."
try {
    $commit=git -C legacy rev-parse HEAD
    if ($commit -ne '9ed27c009a46f647a1be83a8af4efafbdad299ba' -or (git -C legacy status --porcelain)) { throw 'Pinned clean legacy source required' }
    $includes="$UE/Engine/Plugins/Runtime/GeoReferencing/Source/ThirdParty/vcpkg-installed/overlay-x64-windows/include"
    $src=Get-ChildItem legacy/src -Recurse -Filter *.cpp | Where-Object Name -ne main.cpp | ForEach-Object FullName
    New-Item -ItemType Directory -Force Saved/Audit,Content/RoboCell/Tests/golden | Out-Null
    g++ -std=c++17 -O2 -Ilegacy/src "-I$includes" Tools/legacy_export/export.cpp legacy/tests/test_globals.cpp @src -o Saved/Audit/export.exe -lfreeglut -lglu32 -lopengl32 -lwinmm -lgdi32
    if ($LASTEXITCODE) { throw 'Exporter compilation failed' }
    & ./Saved/Audit/export.exe Saved/Audit/classic.json
    if ($LASTEXITCODE) { throw 'Exporter failed' }
    Copy-Item Saved/Audit/classic.json Content/RoboCell/Tests/golden/classic.json
} finally { Pop-Location }
