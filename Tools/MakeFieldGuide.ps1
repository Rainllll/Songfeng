# Create an offline walkthrough from unmodified UE Win64 screenshots.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Screens,
    [Parameter(Mandatory=$true)][string]$Output,
    [switch]$Campaign
)
$ErrorActionPreference='Stop'
$Output=[IO.Path]::GetFullPath($Output)
$Screens=(Resolve-Path -LiteralPath $Screens).Path
if(Test-Path -LiteralPath $Output){throw 'Choose an unused output folder.'}
$checks=Import-Csv -LiteralPath (Join-Path $Screens 'summary.csv')
$items=[ordered]@{}
$template=if($Campaign){'CampaignGuide.html'}else{'FieldGuide.html'}
$cases=if($Campaign){19,20,23}else{16,17,18}
$items['index.html']=(Get-Item -LiteralPath (Join-Path $PSScriptRoot $template)).FullName
$page=Get-Content -LiteralPath $items['index.html'] -Encoding UTF8 -Raw
foreach($case in $cases){
    $passed=@($checks|Where-Object {$_.Case -eq "Case$case" -and $_.Passed -eq 'True' -and $_.Viewport -eq '2560x1440'})
    if(!$passed.Count){throw "Missing verified 1440p run for case $case."}
}
foreach($name in [regex]::Matches($page,'g[0-9]+_[a-z]+\.png').Value|Sort-Object -Unique){
    $case=$name.Split('_')[0].Substring(1)
    if([int]$case -notin $cases){throw "Unexpected case for $name"}
    $image=Get-Item -LiteralPath "$Screens\Case$case\Saved\Screenshots\Songfeng\$name"
    $stream=$image.OpenRead()
    try{
        $header=New-Object byte[] 24
        if($stream.Read($header,0,24) -ne 24 -or [BitConverter]::ToString($header,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
            [BitConverter]::ToString($header,16,8) -ne '00-00-0A-00-00-00-05-A0'){throw "Expected a 2560 x 1440 PNG in $name"}
    }finally{$stream.Dispose()}
    $items[$name]=$image.FullName
}
$count=if($Campaign){8}else{14}
if($items.Count -ne ($count+1)){throw "Expected $count unique screenshots."}
[void][IO.Directory]::CreateDirectory($Output)
foreach($key in $items.Keys){
    $dest=Join-Path $Output $key
    [IO.File]::Copy($items[$key],$dest,$false)
    if((Get-FileHash -LiteralPath $dest).Hash -ne (Get-FileHash -LiteralPath $items[$key]).Hash){throw "Copied file differs $key"}
}
"Verified $($items.Count) files in $Output"
