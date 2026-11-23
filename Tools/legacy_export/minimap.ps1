$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot/../.."
try {
    $src=Get-ChildItem legacy/src -Recurse -Filter *.cpp | Where-Object Name -notin @('main.cpp','Hud.cpp') | ForEach-Object FullName
    New-Item -ItemType Directory -Force Saved/Audit | Out-Null
    g++ -std=c++17 -O2 -Ilegacy/src Tools/legacy_export/minimap.cpp legacy/tests/test_globals.cpp @src -o Saved/Audit/minimap.exe -lfreeglut -lglu32 -lopengl32 -lwinmm -lgdi32
    if ($LASTEXITCODE) { throw 'Mini-map exporter compilation failed' }
    & ./Saved/Audit/minimap.exe Saved/Audit/minimap.csv
    if ($LASTEXITCODE) { throw 'Mini-map export failed' }
    Copy-Item Saved/Audit/minimap.csv Content/RoboCell/Tests/golden/minimap.csv
} finally { Pop-Location }
