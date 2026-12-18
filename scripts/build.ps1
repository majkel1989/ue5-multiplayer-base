# Compiles the project for the editor (what Play and the tests use).
param(
    [ValidateSet('Debug', 'DebugGame', 'Development')]
    [string]$Configuration = 'Development'
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

$build = Join-Path (Get-EngineRoot) 'Engine\Build\BatchFiles\Build.bat'
& $build MultiplayerBaseEditor Win64 $Configuration "-Project=$ProjectFile" -WaitMutex -NoHotReloadFromIDE
exit $LASTEXITCODE
