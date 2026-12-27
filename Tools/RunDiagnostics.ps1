# Local editor checks for Songfeng. Only the test game's controller receives input.
[CmdletBinding()]
param(
    [string]$EngineRoot='E:\UnrealEngine\UE_5.8',
    [string]$Output='E:\UnrealCache\Songfeng\Diagnostics',
    [switch]$Sweep,
    [switch]$SkipMap
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$proj=Join-Path $root 'Songfeng.uproject'
$engine=Join-Path $EngineRoot 'Engine'
$editor=Join-Path $engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$python=Join-Path $engine 'Binaries\ThirdParty\Python3\Win64\python.exe'
foreach($file in @($proj,$editor,$python,(Join-Path $root 'Binaries\Win64\UnrealEditor-Songfeng.dll'))){
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing $file. Check the engine and run BuildWindows.ps1 -Mode Editor."}
}
[void][IO.Directory]::CreateDirectory($Output)
$Output=(Resolve-Path -LiteralPath $Output).Path
& $python -B "$PSScriptRoot\CheckDesign.py"
if($LASTEXITCODE){throw 'Invalid Pass.json'}

function Invoke-SongfengCheck([string]$Name,[string]$Flags,[string]$Success){
    $dir=Join-Path $Output $Name
    [void][IO.Directory]::CreateDirectory($dir)
    $log=Join-Path $Output ($Name+'.log')
    $argsLine='"'+$proj+'" '+$Flags+' -culture=en -nullrhi -nosound -nosplash -nop4 -unattended -NoLiveCoding -NoCrashDialog -NoAnalytics -corelimit=5 -UserDir="'+$dir+'" -AbsLog="'+$log+'"'
    $process=Start-Process -FilePath $editor -ArgumentList $argsLine -WorkingDirectory $root -WindowStyle Hidden -PassThru -RedirectStandardOutput "$log.out" -RedirectStandardError "$log.err"
    if(!$process.WaitForExit(300000)){throw "$Name timeout. Log $log"}
    if($process.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -Pattern $Success -SimpleMatch -Quiet) -or (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error|Ensure condition failed|Assertion failed' -Quiet)){
        throw "$Name failed. See $log"
    }
    Write-Output "$Name passed"
}
if(!$SkipMap){
    Invoke-SongfengCheck 'Map' ('-ExecutePythonScript="'+$PSScriptRoot+'\CheckPinePass.py"') 'PINE_MAP verified'
}
$run='-game -SFTest=8 -benchmark -fps=30'
if($Sweep){$run+=' -SFSweep'}
Invoke-SongfengCheck 'Battle' $run 'PINE_TEST 8 PASS'
$rows=foreach($line in Get-Content -LiteralPath "$Output\Battle.log"){
    if($line -match 'PINE_BENCH policy=(-?\d+) skill=(\d+) trail=([^ ]+) wave=(\d+) hp=(\d+) kills=(\d+) leaked=(\d+) casts=(\d+) combos=(\d+) coins=(\d+) stars=(\d+) dmg=(\d+),(\d+),(\d+),(\d+)'){
        [pscustomobject]@{
            Strategy=[int]$Matches[1]; Skill=[int]$Matches[2]; Gate=$Matches[3].TrimEnd('/')
            Waves=[int]$Matches[4]; Lives=[int]$Matches[5]; Kills=[int]$Matches[6]
            Leaked=[int]$Matches[7]; Casts=[int]$Matches[8]; Shatters=[int]$Matches[9]
            Gold=[int]$Matches[10]; Stars=[int]$Matches[11]; Bow=[int]$Matches[12]
            Cannon=[int]$Matches[13]; Frost=[int]$Matches[14]; Meteor=[int]$Matches[15]
        }
    }
}
$pacing=@(Select-String -LiteralPath "$Output\Battle.log" -Pattern 'PINE_PACE .+ identical=1')
if(@($rows).Count -ne 22 -or $pacing.Count -ne 9){throw 'Missing scenario or pacing results'}
$write=@{LiteralPath="$Output\Balance.csv";Encoding='UTF8'}
if($PSVersionTable.PSVersion.Major -lt 6){$write['NoTypeInformation']=$true}
$rows|Export-Csv @write
$rows|Format-Table Strategy,Skill,Gate,Waves,Kills,Shatters,Gold,Stars
if($Sweep){Select-String -LiteralPath "$Output\Battle.log" -Pattern 'PINE_SWEEP'|ForEach-Object {$_.Line -replace '^.*PINE_SWEEP ',''}}
Write-Output "Report $Output\Balance.csv"
