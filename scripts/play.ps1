# Starts one game window without opening the editor: the start screen, a host, or a client joining one.
# Build first. -OtherVersion makes this game a different version, to see the refusal.
param(
    [Parameter(Mandatory)]
    [ValidateSet('menu', 'host', 'join')]
    [string]$Role,
    [ValidatePattern('^[A-Za-z0-9.:\[\]-]+$')]
    [string]$Address = '127.0.0.1',
    [ValidatePattern('^/[A-Za-z0-9_/]+$')]
    [string]$Map = '/Game/Maps/Arena',
    [switch]$OtherVersion
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

$editor = Join-Path (Get-EngineRoot) 'Engine\Binaries\Win64\UnrealEditor.exe'
$target = switch ($Role) { 'host' { "$($Map)?listen" } 'join' { $Address } default { '' } }
$extra = if ($OtherVersion) { ' -networkversionoverride=1' } else { '' }
$log = Join-Path $ProjectRoot "Saved\Logs\Play-$Role.log"

Start-Process -FilePath $editor `
    -ArgumentList "`"$ProjectFile`" $target -game -windowed -ResX=960 -ResY=540 -AbsLog=`"$log`"$extra"
