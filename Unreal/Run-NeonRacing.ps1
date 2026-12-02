[CmdletBinding()]
param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [switch]$Capture
)

$ErrorActionPreference = 'Stop'
$project = Join-Path $PSScriptRoot 'NeonRacing\NeonRacing.uproject'
$saved = Join-Path (Split-Path $project) 'Saved'
$logs = Join-Path $saved 'Logs'
$report = Join-Path $saved 'ProductionTestReport'
$testLog = Join-Path $logs 'ProductionRaceTests.log'
$bin = Join-Path $EngineRoot 'Engine\Binaries\Win64'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'

& $build NeonRacingEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) {
    throw "Unreal build failed with exit code $LASTEXITCODE."
}

New-Item -ItemType Directory -Path $logs -Force | Out-Null
$testArgs = @(
    ('"{0}"' -f $project)
    '-unattended'
    '-nop4'
    '-NullRHI'
    '-nosound'
    '-ExecCmds="Automation RunTests NeonRacing.Race"'
    '-TestExit="Automation Test Queue Empty"'
    ('-ReportExportPath="{0}"' -f $report)
    ('-abslog="{0}"' -f $testLog)
)
$test = Start-Process (Join-Path $bin 'UnrealEditor-Cmd.exe') -ArgumentList $testArgs -PassThru
if (!$test.WaitForExit(180000)) {
    Stop-Process -Id $test.Id -ErrorAction SilentlyContinue
    throw "Race tests timed out. See $testLog."
}
if ($test.ExitCode -ne 0 -or !(Test-Path -LiteralPath $testLog)) {
    throw "Race test process failed with exit code $($test.ExitCode). See $testLog."
}
$results = @(Select-String -LiteralPath $testLog -Pattern 'Test Completed.*Path=\{NeonRacing\.Race\.')
$failures = @($results | Where-Object Line -NotMatch 'Result=\{Success\}')
if ($results.Count -lt 2 -or $failures.Count -gt 0) {
    throw "Race tests did not all pass. See $testLog."
}
$results | ForEach-Object Line

$playArgs = @(
    ('"{0}"' -f $project)
    '/Engine/Maps/Entry'
    '-game'
    '-windowed'
    '-ResX=1920'
    '-ResY=1080'
    ('-abslog="{0}"' -f (Join-Path $logs 'ProductionPlay.log'))
)
if ($Capture) {
    $playArgs += '-ExecCmds="Shot,csvprofile frames=600"'
}
$game = Start-Process (Join-Path $bin 'UnrealEditor.exe') -ArgumentList $playArgs -PassThru
Write-Output "NeonRacing launched (PID $($game.Id))."
