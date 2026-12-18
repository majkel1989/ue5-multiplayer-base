# Starts one game window without opening the editor: a host, or a client joining one. Build first.
param(
    [Parameter(Mandatory)]
    [ValidateSet('host', 'join')]
    [string]$Role,
    [ValidatePattern('^[A-Za-z0-9.:\[\]-]+$')]
    [string]$Address = '127.0.0.1',
    [ValidatePattern('^/[A-Za-z0-9_/]+$')]
    [string]$Map = '/Game/Maps/Arena'
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

$editor = Join-Path (Get-EngineRoot) 'Engine\Binaries\Win64\UnrealEditor.exe'
$target = if ($Role -eq 'host') { "$($Map)?listen" } else { $Address }
$log = Join-Path $ProjectRoot "Saved\Logs\Play-$Role.log"

Start-Process -FilePath $editor `
    -ArgumentList "`"$ProjectFile`" $target -game -windowed -ResX=960 -ResY=540 -AbsLog=`"$log`""
