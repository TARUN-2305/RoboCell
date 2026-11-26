$ErrorActionPreference='Stop'
& "$PSScriptRoot/build.ps1"
& "$PSScriptRoot/characters.ps1"
& "$PSScriptRoot/validate.ps1"
& "$PSScriptRoot/factory.ps1"
& "$PSScriptRoot/smoke.ps1"
& "$PSScriptRoot/test.ps1"
