# Runs the project's automation tests without opening the editor window. Build first.
# Exits 0 only if at least one test ran and every test passed.
param(
    [string]$Filter = 'MultiplayerBase',
    [int]$TimeoutMinutes = 15
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'engine.ps1')

$editor = Join-Path (Get-EngineRoot) 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$reportDir = Join-Path $ProjectRoot 'Saved\TestReport'
$log = Join-Path $ProjectRoot 'Saved\Logs\Test.log'

# A report left over from an earlier run must never count.
if (Test-Path -LiteralPath $reportDir) { Remove-Item -LiteralPath $reportDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $reportDir | Out-Null

# One string, so the quotes reach the engine the same way from Windows PowerShell and PowerShell 7.
$arguments = "`"$ProjectFile`" -ExecCmds=`"Automation RunTests $Filter; Quit`" " +
    "-TestExit=`"Automation Test Queue Empty`" -ReportExportPath=`"$reportDir`" -AbsLog=`"$log`" " +
    '-unattended -nopause -nosplash -nosound -nullrhi'

# Not Start-Process -Wait: it would also wait for helpers the engine leaves running.
$process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru -NoNewWindow `
    -RedirectStandardOutput (Join-Path $reportDir 'stdout.txt')
$null = $process.Handle # without this, ExitCode stays empty
if (-not $process.WaitForExit($TimeoutMinutes * 60 * 1000)) {
    $process.Kill()
    Write-Host "FAILED: no result after $TimeoutMinutes minutes. Log: $log"
    exit 1
}

$reportFile = Join-Path $reportDir 'index.json'
if (-not (Test-Path -LiteralPath $reportFile)) {
    Write-Host "FAILED: no test report (engine exit code $($process.ExitCode)). Log: $log"
    exit 1
}
$report = Get-Content -Raw -Encoding UTF8 -LiteralPath $reportFile | ConvertFrom-Json

foreach ($test in $report.tests) {
    Write-Host "$($test.state)  $($test.fullTestPath)"
}
$passed = $report.succeeded + $report.succeededWithWarnings
Write-Host "Passed: $passed, failed: $($report.failed), not run: $($report.notRun), engine exit code: $($process.ExitCode)"

if ($passed -eq 0 -or $report.failed -gt 0 -or $report.notRun -gt 0 -or $process.ExitCode -ne 0) {
    Write-Host "FAILED. Log: $log"
    exit 1
}
exit 0
