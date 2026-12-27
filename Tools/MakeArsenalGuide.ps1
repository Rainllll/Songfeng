# Assemble the v0.6.0 offline player from two MP4s and the native game screenshots.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Screens,
    [Parameter(Mandatory=$true)][string]$Motion,
    [Parameter(Mandatory=$true)][string]$Towers,
    [Parameter(Mandatory=$true)][string]$Encoder,
    [Parameter(Mandatory=$true)][string]$Output,
    [string]$Winter
)
$ErrorActionPreference='Stop'
$dst=[IO.Path]::GetFullPath($Output)
if(Test-Path -LiteralPath $dst){throw 'Choose a new guide directory'}
$bin=(Resolve-Path -LiteralPath $Encoder).Path
$bundle=[ordered]@{
    '行军动作对比.mp4'=$Motion
    '引雷塔与回刃塔.mp4'=$Towers
    'index.html'=(Join-Path $PSScriptRoot 'ArsenalGuide.html')
}
$images=[ordered]@{
    '五塔建造菜单'='g28_picker'
    '松风关第一波'='g30_writePass'
    '寒川渡第一波'='g30_writeFord'
    '引雷传导预览'='g28_chainAim'
    '回刃往返预览'='g28_bladeAim'
    '引雷塔图鉴'='g28_chainGuide'
    '回刃塔图鉴'='g28_bladeGuide'
    '寒川渡六人连雷'='g29_take0_19'
}
foreach($entry in $images.GetEnumerator()){
    $dir=if($Winter -and $entry.Value -eq 'g28_chainAim'){$Winter}else{$Screens}
    $name=$entry.Value+'.png'
    $matches0=@(Get-ChildItem -File -LiteralPath $dir -Recurse -Filter $name)
    if($matches0.Count -ne 1){throw "Expected exactly one $name under $dir"}
    $bundle[$entry.Key+'.png']=$matches0[0].FullName
}
foreach($source in $bundle.Values){
    if(!(Test-Path -LiteralPath $source -PathType Leaf) -or (Get-Item -LiteralPath $source).Length -eq 0){
        throw "Missing $source"
    }
}
[void][IO.Directory]::CreateDirectory($dst)
$poster=Join-Path $dst '行军对比画面.png'
& $bin -hide_banner -nostdin -loglevel error -n -ss 0.5 -i $Motion -frames:v 1 -update 1 $poster
if($LASTEXITCODE -or !(Test-Path -LiteralPath $poster)){throw 'Could not extract the motion poster'}
foreach($entry in $bundle.GetEnumerator()){
    $path=Join-Path $dst $entry.Key
    [IO.File]::Copy((Resolve-Path -LiteralPath $entry.Value).Path,$path,$false)
    if((Get-FileHash -LiteralPath $entry.Value).Hash -ne (Get-FileHash -LiteralPath $path).Hash){
        throw "Guide copy failed for $path"
    }
}
Join-Path $dst 'index.html'
