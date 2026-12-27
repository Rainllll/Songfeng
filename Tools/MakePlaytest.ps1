# Build a self-contained x64 playtest ZIP from the UE Shipping stage.
[CmdletBinding()]
param(
    [string]$Stage=(Join-Path $PSScriptRoot '..\Saved\StagedBuilds\Windows'),
    [string]$EngineRoot='E:\UnrealEngine\UE_5.8',
    [string]$Output=(Join-Path $PSScriptRoot '..\Saved\Playtest')
)
$ErrorActionPreference='Stop'
$Stage=(Resolve-Path -LiteralPath $Stage).Path
$Project=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$match=Select-String -LiteralPath (Join-Path $Project 'Config\DefaultGame.ini') -Pattern '^ProjectVersion=(\d+\.\d+\.\d+)$'
if(!$match){throw 'Expected a three-part project version'}
$version=$match.Matches[0].Groups[1].Value
$doc=Join-Path $Project 'Docs\玩法说明.txt'
if(!(Select-String -LiteralPath $doc -SimpleMatch ('v'+$version) -Quiet)){throw 'Update the playtest guide to match the project version.'}
$redist=Join-Path $EngineRoot 'Engine\Extras\Redist\en-us\vc_redist.x64.exe'
# Stage only the build manifest and cooked content. Never pick up a player's local files.
$entries=@{}
function Add-SongfengPayloadFile([string]$File,[string]$RelativeName) {
    $info=Get-Item -LiteralPath $File -Force
    if($info.PSIsContainer -or ($info.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "Expected regular file $File"}
    $key='Songfeng/'+$RelativeName
    if($entries.ContainsKey($key)){throw "Duplicate payload entry $key"}
    $entries[$key]=$info.FullName
}
$manifest=Join-Path $Stage 'Manifest_NonUFSFiles_Win64.txt'
foreach($row in Get-Content -LiteralPath $manifest -Encoding UTF8){
    if(!$row.Trim()){continue}
    $relative=($row -split '\t',2)[0].Replace('\','/')
    if($relative -notmatch '^(Songfeng\.exe|NOTICES\.txt|Songfeng/Binaries/Win64/[^:]+|Engine/(Content|Binaries|Config|Plugins)/[^:]+)$' -or
       $relative -match '(^|/)(\.|\.\.|Saved|Intermediate|Source|Logs)(/|$)|\.(pdb|sav|lnk|log|dmp|tmp|csv|json|zip)$'){
        if($relative -match '^Engine/Extras/Redist/en-us/vc_redist\.(x64|arm64)\.exe$'){continue}
        throw "Review unexpected staged file $relative"
    }
    Add-SongfengPayloadFile (Join-Path $Stage $relative) $relative
}
foreach($fileName in 'global.ucas','global.utoc','Songfeng-Windows.pak','Songfeng-Windows.ucas','Songfeng-Windows.utoc'){
    $relative='Songfeng/Content/Paks/'+$fileName
    Add-SongfengPayloadFile (Join-Path $Stage $relative) $relative
}
foreach($required in 'Songfeng.exe','Songfeng/Binaries/Win64/Songfeng-Win64-Shipping.exe','NOTICES.txt'){
    if(!$entries.ContainsKey('Songfeng/'+$required)){throw "Not a complete shipping stage. Missing $required"}
}
Add-SongfengPayloadFile $redist 'Engine/Extras/Redist/en-us/vc_redist.x64.exe'
Add-SongfengPayloadFile $doc '玩法说明.txt'
[void][IO.Directory]::CreateDirectory($Output)
$Output=(Resolve-Path -LiteralPath $Output).Path
$final=Join-Path $Output "烽起关山-Win64-v$version.zip"
if(Test-Path -LiteralPath $final){throw "Archive exists, choose a different Output or update the project version. $final"}
$tmp=Join-Path $Output ('Songfeng-'+[Guid]::NewGuid().ToString('N')+'.partial')
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip=[IO.Compression.ZipFile]::Open($tmp,[IO.Compression.ZipArchiveMode]::Create,[Text.Encoding]::UTF8)
try {
    foreach($key in $entries.Keys|Sort-Object){
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$entries[$key],$key,[IO.Compression.CompressionLevel]::Optimal)
    }
} finally {$zip.Dispose()}
$zip=[IO.Compression.ZipFile]::OpenRead($tmp)
try {
    if($zip.Entries.Count -ne $entries.Count){throw 'Incomplete archive'}
    foreach($entry in $zip.Entries){
        $stream=$entry.Open()
        try {$actual=(Get-FileHash -Algorithm SHA256 -InputStream $stream).Hash} finally {$stream.Dispose()}
        $expected=(Get-FileHash -Algorithm SHA256 -LiteralPath $entries[$entry.FullName]).Hash
        if($actual -ne $expected){throw "Entry mismatch $($entry.FullName)"}
    }
} finally {$zip.Dispose()}
Move-Item -LiteralPath $tmp -Destination $final
[pscustomobject]@{
    Playtest=$final
    Files=$entries.Count
    MiB=[Math]::Round((Get-Item -LiteralPath $final).Length/1MB,1)
    SHA256=(Get-FileHash -LiteralPath $final -Algorithm SHA256).Hash
}
