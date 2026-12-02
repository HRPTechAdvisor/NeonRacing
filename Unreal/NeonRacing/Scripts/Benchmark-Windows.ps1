param([Parameter(Mandatory=$true)][string]$Exe,[ValidateSet('1080p','4K','8K')][string]$Mode='4K')
$ErrorActionPreference='Stop'
if(!(Test-Path $Exe)){throw 'Build executable first'}
$size=@{'1080p'=@(1920,1080);'4K'=@(3840,2160);'8K'=@(7680,4320)}[$Mode]
& $Exe "-ResX=$($size[0])" "-ResY=$($size[1])" -windowed '-ExecCmds=r.ScreenPercentage 100,t.MaxFPS 0,stat unit,stat fps' -log
