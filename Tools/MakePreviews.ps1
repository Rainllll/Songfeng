# Regenerate the two native 2:1 stage stills after changing the 3D scenes.
[CmdletBinding()]
param(
    [string]$EngineRoot='E:\UnrealEngine\UE_5.8',
    [string]$Output='E:\UnrealCache\Songfeng\Previews',
    [switch]$ImportOnly
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$proj=Join-Path $root 'Songfeng.uproject'
$editor=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
[void][IO.Directory]::CreateDirectory($Output)
$Output=(Resolve-Path -LiteralPath $Output).Path
function Invoke-SongfengRender([string]$Name,[string]$Flags,[string]$Check) {
    $dir=Join-Path $Output $Name
    [void][IO.Directory]::CreateDirectory($dir)
    $log=Join-Path $Output ($Name+'.log')
    $line='"'+$proj+'" '+$Flags+' -culture=en -nosound -nosplash -nop4 -unattended -NoLiveCoding -NoCrashDialog -NoAnalytics -corelimit=5 -UserDir="'+$dir+'" -AbsLog="'+$log+'"'
    $proc=Start-Process -FilePath $editor -ArgumentList $line -WorkingDirectory $root -WindowStyle Hidden -PassThru -RedirectStandardOutput "$log.out" -RedirectStandardError "$log.err"
    if(!$proc.WaitForExit(360000)){throw "Render timed out. See $log"}
    if($proc.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch $Check -Quiet) -or (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error|Assertion failed' -Quiet)){
        throw "Render failed. See $log"
    }
}
$names=@('T_PinePass','T_Frostford')
for($i=1; $i -le $names.Count; $i++){
    if(!$ImportOnly){
        $flags="-game -SFTest=26 -SFShots -SFChapter=$i -SFQuality=2 -benchmark -fps=30 -RenderOffscreen -windowed -ForceRes -ResX=2048 -ResY=1024"
        Invoke-SongfengRender "Scenic$i" $flags 'PINE_TEST 26 PASS'
    }
    $file=Join-Path $Output "Scenic$i\Saved\Screenshots\Songfeng\g26_landscape.png"
    Copy-Item -LiteralPath $file -Destination (Join-Path $Output ($names[$i-1]+'.png')) -Force
}
$previous=$env:SONGFENG_LANDSCAPES
try {
    $env:SONGFENG_LANDSCAPES=$Output
    Invoke-SongfengRender 'Import' ('-nullrhi -ExecutePythonScript="'+$PSScriptRoot+'\ImportPreviews.py"') 'CHAPTER_ART imported'
    foreach($name in $names) {
        if(!(Select-String -LiteralPath "$Output\Import.log" -SimpleMatch "CHAPTER_ART imported $name" -Quiet)){throw "Missing $name"}
        Get-Item -LiteralPath "$root\Content\Art\$name.uasset" | Select-Object Name,Length
    }
} finally {
    $env:SONGFENG_LANDSCAPES=$previous
}
