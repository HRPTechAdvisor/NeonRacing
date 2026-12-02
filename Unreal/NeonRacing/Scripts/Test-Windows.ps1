param([string]$EngineRoot='C:\Program Files\Epic Games\UE_5.8')
$ErrorActionPreference='Stop'
$Root=Split-Path $PSScriptRoot -Parent
$Project=Join-Path $Root 'NeonRacing.uproject'
$Build=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Editor=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if(!(Test-Path $Build) -or !(Test-Path $Editor)){throw 'Install Unreal Engine and C++ build tools first'}
& $Build NeonRacingEditor Win64 Development "-Project=$Project" -WaitMutex
if($LASTEXITCODE -ne 0){throw 'Editor compilation failed'}
& $Editor $Project -unattended -nop4 -NullRHI -nosound '-ExecCmds=Automation RunTests NeonRacing.Race' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$Root\Saved\TestReport" -log
if($LASTEXITCODE -ne 0){throw 'Automation process failed'}
$Report=Join-Path $Root 'Saved\TestReport\index.json'
if(!(Test-Path $Report)){throw 'No automation report produced'}
$Results=Get-Content $Report -Raw | ConvertFrom-Json
if($Results.failed -gt 0 -or $Results.succeeded -lt 2){throw 'Expected two successful race tests'}
Write-Output 'Race automation tests passed'
