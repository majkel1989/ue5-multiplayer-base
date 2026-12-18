# Shared by build.ps1 and test.ps1: finds the project and the engine it is pinned to.

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$ProjectFile = Join-Path $ProjectRoot 'MultiplayerBase.uproject'

function Get-EngineRoot {
    $version = (Get-Content -Raw -LiteralPath $ProjectFile | ConvertFrom-Json).EngineAssociation

    # UE_ROOT wins; otherwise ask the registry (per-user entry first, then the launcher's).
    $root = $env:UE_ROOT
    if (-not $root) {
        $root = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$version
    }
    if (-not $root) {
        $root = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue).InstalledDirectory
    }
    if (-not $root) {
        throw "Unreal Engine $version not found. Set the UE_ROOT environment variable to its install folder."
    }

    $versionFile = Join-Path $root 'Engine\Build\Build.version'
    if (-not (Test-Path -LiteralPath $versionFile)) {
        throw "No Unreal Engine at '$root' (from UE_ROOT or the registry)."
    }
    $found = Get-Content -Raw -LiteralPath $versionFile | ConvertFrom-Json
    if ("$($found.MajorVersion).$($found.MinorVersion)" -ne $version) {
        throw "The project is pinned to Unreal Engine $version, but '$root' is $($found.MajorVersion).$($found.MinorVersion)."
    }
    return $root
}
