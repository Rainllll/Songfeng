# Assemble paired frames captured with -SFTest=10. Images stay byte-for-byte identical.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Before,
    [Parameter(Mandatory=$true)][string]$After,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference='Stop'
$items=@()
foreach ($side in 'before','after'){
    $dir=if ($side -eq 'before'){$Before}else{$After}
    foreach($name in 'brook','title','start','field','towers','gate'){
        $src=Join-Path $dir ('g10_'+$name+'.png')
        $data=[IO.File]::ReadAllBytes($src)
        if($data.Length -lt 40000 -or [BitConverter]::ToString($data,16,8) -ne '00-00-07-80-00-00-04-38'){throw "Expected a 1920 x 1080 frame in $src"}
        $items+=[pscustomobject]@{Source=$src;Dest=(Join-Path (Join-Path $Output $side) ('g10_'+$name+'.png'))}
    }
}
$items+=[pscustomobject]@{Source=(Join-Path $PSScriptRoot 'Compare.html');Dest=(Join-Path $Output 'index.html')}
foreach ($entry in $items){
    if (Test-Path -LiteralPath $entry.Dest){throw "Existing file $($entry.Dest)"}
}
foreach($entry in $items){
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($entry.Dest)))
    [IO.File]::Copy($entry.Source,$entry.Dest,$false)
    if((Get-FileHash -LiteralPath $entry.Source).Hash -ne (Get-FileHash -LiteralPath $entry.Dest).Hash){throw 'Gallery mismatch'}
}
"Gallery $Output / $($items.Count) verified files"
