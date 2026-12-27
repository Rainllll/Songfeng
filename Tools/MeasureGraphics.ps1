# Offscreen Game viewport. Report measured wall-clock intervals, not the fixed simulation rate.
[CmdletBinding(DefaultParameterSetName='Run')]
param(
    [Parameter(ParameterSetName='Run')][string]$EngineRoot='E:\UnrealEngine\UE_5.8',
    [Parameter(ParameterSetName='Run')][ValidateRange(0,2)][int]$Quality=2,
    [Parameter(ParameterSetName='Run')][ValidateRange(640,7680)][int]$Width=2560,
    [Parameter(ParameterSetName='Run')][ValidateRange(360,4320)][int]$Height=1440,
    [Parameter(ParameterSetName='Read',Mandatory=$true)][string]$FixtureLog,
    [Parameter(ParameterSetName='Read',Mandatory=$true)][string]$BattleLog,
    [string]$Output='E:\UnrealCache\Songfeng\VisualTests'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$uproject=Join-Path $root 'Songfeng.uproject'
[void][IO.Directory]::CreateDirectory($Output)
$Output=(Resolve-Path -LiteralPath $Output).Path
function Invoke-SongfengProbe([int]$Case,[int]$Step,[string]$Label) {
    $exe=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
    $sub=Join-Path $Output $Label
    [void][IO.Directory]::CreateDirectory($sub)
    $log=Join-Path $sub 'Probe.log'
    $opts='"'+$uproject+'" -game -UserDir="'+$sub+'" -AbsLog="'+$log+'"'
    $opts+=' -RenderOffscreen -windowed -ForceRes -d3d12 -NoSplash -NoP4 -NoLiveCoding -NoAnalytics -NoCrashDialog'
    $opts+=' -culture=zh-Hans -unattended -nosound -benchmark -corelimit=7 -SFStyle=1'
    $opts+=" -SFQuality=$Quality -SFTest=$Case -fps=$Step -ResX=$Width -ResY=$Height"
    $task=Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList $opts -WindowStyle Hidden -PassThru
    if(!$task.WaitForExit(720000)){throw "Timeout for $Label. See $log"}
    if($task.ExitCode -ne 0){throw "Game exited $($task.ExitCode). See $log"}
    return $log
}
if($PSCmdlet.ParameterSetName -eq 'Run'){
    $FixtureLog=Invoke-SongfengProbe 11 60 'Table'
    $BattleLog=Invoke-SongfengProbe 1 30 'Battle'
}
function Read-SongfengProbe([string]$Path,[int]$Case){
    $s=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $Path).Path)
    if($s -notmatch "PINE_TEST $Case PASS " -or $s -match 'PINE_FILM|Fatal error|Assertion failed'){throw "Invalid probe in $Path"}
    if($s -notmatch 'PINE_PICTURE quality=(\d) screen=(\d+) shadow=(\d+) aa=(\d+)'){throw "Missing picture settings in $Path"}
    $preset=$Matches[1]; $percent=$Matches[2]; $shadow=$Matches[3]; $aa=$Matches[4]
    if($s -notmatch '-ResX=(\d+) -ResY=(\d+)'){throw "Missing viewport in $Path"}
    $size=$Matches[1]+'x'+$Matches[2]
    $pattern='PINE_(?:VISUAL scene=(2|3) size=(\d+x\d+) samples|LIVE combat_frames)=(\d+) mean_ms=([0-9.]+) p50=([0-9.]+) p95=([0-9.]+) p99=([0-9.]+)'
    foreach($entry in [regex]::Matches($s,$pattern)){
        $g=$entry.Groups
        if($g[2].Success -and $size -ne $g[2].Value){throw "Mismatched viewport in $Path"}
        $label=switch($g[1].Value){ '2' {'Overview'} '3' {'Bridge'} default {'Battle'} }
        [pscustomobject]@{
            Scene=$label;Viewport=$size;Quality=$preset;ScreenPercent=$percent
            ShadowLimit=$shadow;AA=$aa;Frames=$g[3].Value;MeanMs=$g[4].Value
            P50Ms=$g[5].Value;P95Ms=$g[6].Value;P99Ms=$g[7].Value
        }
    }
}
$rows=@(Read-SongfengProbe $FixtureLog 11;Read-SongfengProbe $BattleLog 1)
if(($rows.Scene -join ',') -ne 'Overview,Bridge,Battle' -or $rows[0].Frames -ne '720' -or $rows[1].Frames -ne '720' -or [int]$rows[2].Frames -le 0){throw 'Incomplete probe'}
if(@($rows|Group-Object Viewport,Quality,ScreenPercent,ShadowLimit,AA).Count -ne 1){throw 'Settings changed across runs'}
if($PSCmdlet.ParameterSetName -eq 'Run' -and $rows[0].Quality -ne $Quality){throw 'Unexpected quality level'}
$rows|Export-Csv -LiteralPath (Join-Path $Output 'Graphics.csv') -Encoding UTF8
$rows|Format-Table Scene,Viewport,Quality,Frames,MeanMs,P50Ms,P95Ms,P99Ms -AutoSize
