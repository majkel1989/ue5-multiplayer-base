# Packages the game into Saved/Package/Windows: a folder that runs on a PC without the engine.
# Close the editor and every game window first. The previous package, with any settings changed in it, is replaced.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

$packageDir = Join-Path $ProjectRoot 'Saved\Package'
$game = Join-Path $packageDir 'Windows\MultiplayerBase.exe'

# A package left over from an earlier run must never count.
if (Test-Path -LiteralPath $packageDir) { Remove-Item -LiteralPath $packageDir -Recurse -Force }

# Development, not Shipping: it keeps the log and the settings next to the game. The debug symbols (400 MB) stay here.
$uat = Join-Path (Get-EngineRoot) 'Engine\Build\BatchFiles\RunUAT.bat'
& $uat BuildCookRun "-project=$ProjectFile" -target=MultiplayerBase -platform=Win64 -clientconfig=Development `
    -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$packageDir" -unattended -utf8output -noP4
if ($LASTEXITCODE -ne 0) {
    Write-Host "FAILED: the engine's packaging tool ended with exit code $LASTEXITCODE"
    exit 1
}
if (-not (Test-Path -LiteralPath $game)) {
    Write-Host "FAILED: no game at $game"
    exit 1
}

$size = (Get-ChildItem -LiteralPath $packageDir -Recurse -File | Measure-Object -Property Length -Sum).Sum
Write-Host ("Packaged: {0} ({1:N0} MB)" -f (Split-Path -Parent $game), ($size / 1MB))
exit 0
