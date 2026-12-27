# Convert a game, gameplay with intro, interface, or tower capture with a local FFmpeg build.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Reel,
    [Parameter(Mandatory=$true)][string]$Encoder,
    [Parameter(Mandatory=$true)][string]$Output,
    [switch]$Towers,
    [switch]$Battle,
    [switch]$Intro
)
$ErrorActionPreference='Stop'
$dir=(Resolve-Path -LiteralPath $Reel).Path
$enc=(Resolve-Path -LiteralPath $Encoder).Path
$film=[IO.Path]::GetFullPath($Output)
if([IO.Path]::GetExtension($film) -ne '.mp4'){throw 'Expected an MP4 output path'}
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($film))
$log=$film+'.encode.log'
$verifyLog=$film+'.verify.log'

function Get-ImageDimensions([string]$Path) {
  $stream=[IO.File]::OpenRead($Path)
  try {
   $bytes=New-Object byte[] 24
   if ($stream.Read($bytes,0,24) -ne 24) {throw "Bad file $Path"}
   $w=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,16))
   $h=[Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,20))
   return ("{0}x{1}" -f $w,$h)
  } finally {$stream.Dispose()}
}

if ($Intro -and !$Battle){ throw 'Use -Intro with -Battle for a gameplay capture containing -SFIntro' }
$count=if ($Towers){360}elseif($Intro){1080}else{900}
$duration=[int]($count/30)
$fade=($duration-0.25).ToString('0.00',[Globalization.CultureInfo]::InvariantCulture)
if ($Towers -and $Battle){ throw 'Choose one reel type' }
$caption=if ($Towers){'塔旁轮盘'}elseif($Battle){'松风与战鼓'}else{'布阵与操作'}
$frames=@(Get-ChildItem -LiteralPath $dir -File -Filter 'Frame*.png'|Sort-Object Name)
if ($frames.Count -ne $count){throw 'Unexpected frame count'}
$bytes=(Get-Item -LiteralPath "$dir\sound.pcm").Length
if ($bytes -eq $duration*32000*4) {$rate=32000;$channels=2;$version='0.3.5'}
elseif ($bytes -eq $duration*24000*2) {$rate=24000;$channels=1;$version='0.3.4'}
else {throw 'Unexpected audio length'}
$title="松风关 · $caption · v$version"
if ($Intro) {
    $settings=Get-Content -LiteralPath "$PSScriptRoot\..\Config\DefaultGame.ini" -Raw -Encoding UTF8
    if($settings -notmatch '(?m)^ProjectVersion=([0-9.]+)'){throw 'Missing project version'}
    $title="烽起关山 · 第一关 松风关 · v$($Matches[1])"
}
for ($i=0;$i -lt $count;$i++){
 $frame=$frames[$i]
 if ($frame.Name -ne ('Frame{0:d5}.png' -f $i) -or (Get-ImageDimensions $frame.FullName) -ne '2560x1440'){throw "Invalid $i"}
}
if (Test-Path -LiteralPath $film){throw 'File already exists'}
"Verified $($frames.Count) 1440p frames and $duration s of PCM"
& $enc -hide_banner -nostdin -loglevel info -framerate 30 -start_number 0 -threads 3 -i "$dir\Frame%05d.png" -f s16le -ar $rate -ac $channels -i "$dir\sound.pcm" -map 0:v:0 -map 1:a:0 -vf 'scale=out_color_matrix=bt709:in_range=full:out_range=limited,format=yuv420p' -c:v libx264 -threads 5 -crf 15 -preset fast -profile:v high -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv -c:a aac -ar 48000 -b:a 192k -af "afade=t=out:st=${fade}:d=0.25" -metadata "title=$title" -movflags +faststart -n $film 2> $log
if ($LASTEXITCODE -ne 0) {Get-Content -LiteralPath $log -Tail 9;throw "Encoding error"}
& $enc -hide_banner -nostdin -nostats -xerror -threads 4 -i $film -map 0:v:0 -map 0:a:0 -vf 'blackdetect=d=0.1:pix_th=0.05' -af 'volumedetect' -f null - 2> $verifyLog
if($LASTEXITCODE -ne 0){throw 'Decoding error'}
$info=Get-Content -LiteralPath $verifyLog -Raw
if ($info -notmatch '2560x1440' -or $info -notmatch ('Duration: 00:00:'+$duration+'\.0') -or $info -notmatch ('frame=\s*'+$count+'\b') -or $info -notmatch 'Audio: aac' -or $info -notmatch '30 fps' -or $info -match 'black_start:' -or $info -notmatch 'max_volume: (-?[0-9\.]+) dB') {Get-Content -LiteralPath $verifyLog -Tail 12;throw 'Inspect decoded file'}
if([double]$Matches[1] -lt -55){throw 'No sound'}
Select-String -LiteralPath $verifyLog -Pattern 'Duration:|Stream #0:0.*h264|frame=|mean_volume|max_volume'|ForEach-Object {$_.Line}
Get-FileHash -LiteralPath $film -Algorithm SHA256
Get-Item -LiteralPath $film |Format-List Name,Length
