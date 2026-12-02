param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [ValidateSet('1080p','4K','8K')][string]$Mode = '4K',
    [switch]$Automated,
    [ValidateRange(6,180)][int]$Seconds = 15,
    [ValidateSet('Full','Lightweight','Both')][string]$Detail = 'Full'
)
$ErrorActionPreference = 'Stop'
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$size = @{'1080p'=@(1920,1080); '4K'=@(3840,2160); '8K'=@(7680,4320)}[$Mode]
$resolution = "-ResX=$($size[0]) -ResY=$($size[1]) -windowed"
if (!$Automated) {
    & $Exe "-ResX=$($size[0])" "-ResY=$($size[1])" -windowed '-ExecCmds=r.ScreenPercentage 100,t.MaxFPS 0,stat unit,stat fps' -log
    exit $LASTEXITCODE
}

$inner = Join-Path (Split-Path $Exe) 'NeonRacing\Binaries\Win64\NeonRacing.exe'
if (Test-Path -LiteralPath $inner) { $Exe = $inner }
$project = Split-Path $PSScriptRoot
$reportDirectory = Join-Path $project ('Saved\Benchmarks\' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $reportDirectory | Out-Null
$variants = if ($Detail -eq 'Both') { @('Full','Lightweight') } else { @($Detail) }
foreach ($variant in $variants) {
    $report = Join-Path $reportDirectory "$variant.txt"
    $flags = if ($variant -eq 'Lightweight') { '-NRLightweightDetails' } else { '' }
    $arguments = "$resolution -unattended $flags -NRDriveSeconds=$Seconds -NRDriveReport=""$report"" " +
        '-ExecCmds="r.ScreenPercentage 100,t.MaxFPS 0,r.VSync 0"'
    $process = Start-Process -FilePath $Exe -ArgumentList $arguments -WorkingDirectory (Split-Path $Exe) -PassThru
    if (!$process.WaitForExit(($Seconds + 45) * 1000)) {
        if (!$process.HasExited) { $process.Kill() }
        throw "Benchmark timed out ($variant)"
    }
    if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $report)) {
        throw "Benchmark failed ($variant), exit code $($process.ExitCode)"
    }
    $result = (Get-Content -LiteralPath $report -Raw).Trim()
    "$variant $Mode $result"
}
"Reports: $reportDirectory"
