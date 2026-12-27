# Assemble an offline guide using the Shipping captures from cases 12 and 14.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Screens,
    [Parameter(Mandatory=$true)][string]$Movie,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference='Stop'
$Output=[IO.Path]::GetFullPath($Output)
if(Test-Path -LiteralPath $Output){throw 'Choose a new output directory.'}
$clip=Get-Item -LiteralPath $Movie
if($clip.Extension -ne '.mp4' -or $clip.Length -lt 10000){throw 'Missing tower recording'}
$items=[ordered]@{}
$items['index.html']=(Get-Item -LiteralPath "$PSScriptRoot\TowerGuide.html").FullName
$items['Songfeng-Wheel-1440p.mp4']=$clip.FullName
$page=Get-Content -LiteralPath $items['index.html'] -Encoding UTF8 -Raw
foreach($name in [regex]::Matches($page,'g(12|14)_[a-z]+\.png').Value|Sort-Object -Unique){
    $case=$name.Split('_')[0].Substring(1)
    $image=Get-Item -LiteralPath "$Screens\Case$case\Saved\Screenshots\Songfeng\$name"
    $stream=$image.OpenRead()
    try{
        $header=New-Object byte[] 24
        if($stream.Read($header,0,24) -ne 24 -or [BitConverter]::ToString($header,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
            [BitConverter]::ToString($header,16,8) -ne '00-00-0A-00-00-00-05-A0'){throw "Expected a 2560 x 1440 PNG in $name"}
    }finally{$stream.Dispose()}
    $items[$name]=$image.FullName
}
if($items.Count -ne 10){throw 'Missing tower guide steps'}
[void][IO.Directory]::CreateDirectory($Output)
foreach($key in $items.Keys){
    $dest=Join-Path $Output $key
    [IO.File]::Copy($items[$key],$dest,$false)
    if((Get-FileHash -LiteralPath $dest).Hash -ne (Get-FileHash -LiteralPath $items[$key]).Hash){throw "Copied file differs $key"}
}
"Verified $($items.Count) files in $Output"
