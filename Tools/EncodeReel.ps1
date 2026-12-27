# Encode SFTest=29, or stack two same-camera SFTest=27 captures at 60 fps.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Reel,
    [Parameter(Mandatory=$true)][string]$Encoder,
    [Parameter(Mandatory=$true)][string]$Output,
    [string]$Before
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

function Test-SongfengReel([string]$Folder,[string]$Size) {
    $frames=@(Get-ChildItem -LiteralPath $Folder -File -Filter 'Frame*.png'|Sort-Object Name)
    if($frames.Count -ne 900){throw "Expected 900 frames in $Folder"}
    for ($i=0;$i -lt 900;++$i){
        $file=$frames[$i]
        if($file.Name -ne ('Frame{0:d5}.png' -f $i) -or (Get-ImageDimensions $file.FullName) -ne $Size){throw "Invalid frame $file"}
    }
}
if(Test-Path -LiteralPath $film){throw 'File already exists'}
if((Get-Item -LiteralPath "$dir\sound.pcm").Length -ne 1920000){throw 'Expected 15 seconds of stereo 32 kHz PCM'}
$inputs=@()
if($Before){
    $old=(Resolve-Path -LiteralPath $Before).Path
    Test-SongfengReel $old '1920x540'
    Test-SongfengReel $dir '1920x540'
    $caption='行军动作对比'
    $inputs+=@('-threads','3','-framerate','60','-i',"$old\Frame%05d.png")
    $channel='2:a'
    $mix='[0:v]format=rgb24[o];[1:v]format=rgb24[n];[o][n]vstack=inputs=2,drawbox=x=0:y=538:w=iw:h=4:color=0x072426@0.97:t=fill'
    foreach($row in 0,1){
     $y=36+540*$row
     $hue=@('0xFFE4AC','0x96FFCF')[$row]
     $mark=@('原动作','新动作')[$row]
     $mix+=",drawbox=x=38:y=$($y):w=174:h=66:c=0x051D24@0.91:t=fill,drawbox=x=38:y=$($y):w=6:h=66:c=$($hue):t=fill"
     $mix+=",drawtext=fontfile=msyhbd.ttc:text='$($mark)':fontsize=33:fontcolor=$($hue):x=129-tw/2:y=$($y+33)-th/2"
    }
    $mix+=",drawbox=x=1632:y=36:w=250:h=66:c=0x051D24@0.91:t=fill"
    for($i=0;$i -lt 5;$i++){
     $mark=@('步兵','疾行兵','甲兵过桥','巨像','队列转弯')[$i]
     $gate="between(n,$($i*180),$($i*180+179))"
     $mix+=",drawtext=fontfile=msyhbd.ttc:text='0$($i+1)':fontsize=28:fontcolor=0xffd382:x=1676-tw/2:y=69-th/2:enable='$gate'"
     $mix+=",drawtext=fontfile=msyhbd.ttc:text='$mark':fontsize=31:fontcolor=0xfff3d6:x=1794-tw/2:y=69-th/2:enable='$gate'"
    }
    $mix+=",drawbox=x=1710:y=51:w=2:h=36:c=0xFFE6B1@0.55:t=fill"
}else{
    Test-SongfengReel $dir '1920x1080'
    $caption='引雷塔与回刃塔'
    $channel='1:a'
    $mix='[0:v]format=rgb24,drawbox=x=38:y=36:w=487:h=122:c=0x061E24@0.91:t=fill'
    for($i=0;$i -lt 3;++$i){
        $gate="between(n,$($i*300),$($i*300+299))"
        $color=@('0xE0BCFF','0x86F5BC','0xFFDF94')[$i]
        $title=@('引雷塔  ·  连城','回刃塔  ·  阔刃','双塔合击  ·  聚霆与反锋')[$i]
        $tip=@('雷电可以跨路，最多击中 6 人','刃面加宽，无视护甲，折返再斩一次','每少打 1 人，首击 +35%　回程 +90%')[$i]
        $mix+=",drawbox=x=38:y=36:w=6:h=122:c=$($color):t=fill:enable='$gate'"
        $mix+=",drawtext=fontfile=msyhbd.ttc:text='$title':fontsize=34:fontcolor=$($color):x=70:y=75-th/2:enable='$gate'"
        $mix+=",drawtext=fontfile=msyh.ttc:expansion=none:text='$tip':fontsize=24:fontcolor=0xFFF6DB:x=70:y=124-th/2:enable='$gate'"
    }
}
$mix+=',scale=in_range=full:out_range=limited:out_color_matrix=bt709,format=yuv420p[v]'
$inputs+=@('-threads','3','-framerate','60','-i',"$dir\Frame%05d.png")
$inputs+=@('-f','s16le','-ar','32000','-ac','2','-i',"$dir\sound.pcm")
Push-Location -LiteralPath "$env:WINDIR\Fonts"
try{
    & $enc -hide_banner -nostdin -n @inputs -filter_complex_threads 3 -filter_complex $mix -map '[v]' -map $channel -af 'afade=t=in:d=0.12,afade=t=out:st=14.42:d=0.55' -c:v libx264 -threads 5 -preset fast -crf 17 -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv -g 180 -movflags +faststart -c:a aac -b:a 160k -ar 48000 -metadata "title=烽起关山 · $caption" $film 2> $log
    if($LASTEXITCODE){Get-Content $log -Tail 8;throw 'Encoder failed'}
}finally{Pop-Location}
& $enc -hide_banner -nostdin -nostats -xerror -threads 4 -i $film -filter_threads 3 -vf 'blackdetect=d=0.08:pix_th=0.09,freezedetect=n=-55dB:d=0.51' -af volumedetect -f null - 2> $verifyLog
if($LASTEXITCODE){throw 'Decoding failed'}
$info=Get-Content -LiteralPath $verifyLog -Raw
if($info -notmatch '1920x1080' -or $info -notmatch 'Duration: 00:00:15\.0' -or $info -notmatch 'frame=\s*900\b' -or
   $info -notmatch 'Audio: aac' -or $info -notmatch '60 fps' -or $info -match 'black_start|freeze_start' -or
   $info -notmatch 'max_volume: (-?[0-9.]+) dB' -or [double]$Matches[1] -lt -55){throw "Inspect decoded output in $verifyLog"}
Select-String -LiteralPath $verifyLog -Pattern 'Duration:|Stream #0:0.*h264|frame=|mean_volume|max_volume'|ForEach-Object {$_.Line}
Get-Item -LiteralPath $film|Format-List Name,Length
