# Generates the Visual Studio solution and project files. Run it again after adding, moving or deleting source files.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

# Build.bat, not GenerateProjectFiles.bat: an engine installed by the launcher does not have the latter.
$build = Join-Path (Get-EngineRoot) 'Engine\Build\BatchFiles\Build.bat'
& $build -ProjectFiles "-Project=$ProjectFile" -Game -WaitMutex
exit $LASTEXITCODE
