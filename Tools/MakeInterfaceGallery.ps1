# Assemble the standalone comparison page from unmodified UE screenshots.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string[]]$Before,
    [Parameter(Mandatory=$true)][string[]]$After,
    [Parameter(Mandatory=$true)][string]$Movie,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference='Stop'
$Output=[IO.Path]::GetFullPath($Output)
if(Test-Path -LiteralPath $Output){throw 'Choose a new output directory.'}
$movieFile=Get-Item -LiteralPath $Movie
if($movieFile.Extension -ne '.mp4' -or $movieFile.Length -lt 10000){throw 'Missing recording'}
$items=[ordered]@{}
$items['Songfeng-UI-1440p.mp4']=$movieFile.FullName
$items['index.html']=(Get-Item -LiteralPath "$PSScriptRoot\InterfaceGallery.html").FullName
$paired=@('title','start','tower','field','pause','guide','report')
$shots=[ordered]@{
    title='g10_title'
    start='g10_start'
    picker='g12_picker'
    short='g12_short'
    upgrade='g12_upgrade'
    tower='g3_tower'
    field='g10_field'
    aim='g13_step688'
    pause='g3_pause'
    settings='g12_settings'
    guide='g0_guide'
    enemy='g12_enemy'
    report='g1_report'
}
function Find-SongfengFrame([string[]]$Folders,[string]$Name) {
    $case=$Name.Split('_')[0].Substring(1)
    foreach($dir in $Folders){
        foreach($sub in '',"Case$case\Saved\Screenshots\Songfeng\",'Saved\Screenshots\Songfeng\'){
            $file=Join-Path $dir ($sub+$Name+'.png')
            if(!(Test-Path -LiteralPath $file -PathType Leaf)){continue}
            $bytes=New-Object byte[] 24
            $stream=[IO.File]::OpenRead($file)
            try{
                if($stream.Read($bytes,0,24) -ne 24 -or [BitConverter]::ToString($bytes,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
                    [BitConverter]::ToString($bytes,16,8) -ne '00-00-0A-00-00-00-05-A0'){throw "Expected a 2560 x 1440 PNG in $file"}
            }finally{$stream.Dispose()}
            return (Get-Item -LiteralPath $file).FullName
        }
    }
    throw "Missing $Name.png"
}
foreach($name in $shots.Keys){
    $items["Current\$name.png"]=Find-SongfengFrame $After $shots[$name]
    if($name -in $paired){$items["Previous\$name.png"]=Find-SongfengFrame $Before $shots[$name]}
}
foreach($key in $items.Keys){
    $dest=Join-Path $Output $key
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
    [IO.File]::Copy($items[$key],$dest,$false)
    if((Get-FileHash -LiteralPath $dest).Hash -ne (Get-FileHash -LiteralPath $items[$key]).Hash){throw "Copied file differs $key"}
}
"Verified $($items.Count) files in $Output"
