# Layered mountain gate, rendered at native resolution for each icon size.
param([string]$Directory = (Join-Path $PSScriptRoot '..\Build\Windows'))
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
[void][IO.Directory]::CreateDirectory($Directory)
function Get-GateColor([string]$Hex) { [Drawing.ColorTranslator]::FromHtml('#'+$Hex) }
function Add-GateFacet([string]$Hex,[int[]]$Coordinates) {
    $points=for($k=0;$k -lt $Coordinates.Count;$k+=2){[Drawing.Point]::new($Coordinates[$k],$Coordinates[$k+1])}
    $brush=[Drawing.SolidBrush]::new((Get-GateColor $Hex))
    try { $canvas.FillPolygon($brush,[Drawing.Point[]]$points) } finally { $brush.Dispose() }
}
$sizes=16,24,32,48,64,128,256
$bytes=[Collections.Generic.List[byte[]]]::new()
foreach($size in $sizes) {
    $bmp=[Drawing.Bitmap]::new($size,$size)
    $canvas=[Drawing.Graphics]::FromImage($bmp)
    $canvas.SmoothingMode='AntiAlias'
    $canvas.ScaleTransform(($size/256),($size/256))
    $path=[Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc(5,5,99,99,180,90)
    $path.AddArc(152,5,99,99,270,90)
    $path.AddArc(152,152,99,99,0,90)
    $path.AddArc(5,152,99,99,90,90)
    $path.CloseFigure()
    $bg=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.Rectangle]::new(0,0,256,256),(Get-GateColor '175253'),(Get-GateColor '051D28'),80)
    $canvas.FillPath($bg,$path)
    Add-GateFacet 'AF482D' @(69,114,187,114,187,203,69,203)
    Add-GateFacet 'F3A650' @(61,133,195,133,195,146,61,146)
    Add-GateFacet '602D29' @(72,145,186,145,186,202,72,202)
    Add-GateFacet 'FFD080' @(99,201,99,172,110,159,128,154,146,159,157,172,157,201)
    Add-GateFacet '0C2C33' @(109,203,109,175,119,166,136,166,147,175,147,203)
    Add-GateFacet 'F48546' @(81,113,95,113,95,203,81,203)
    Add-GateFacet 'F48546' @(162,113,176,113,176,203,162,203)
    Add-GateFacet 'FFE4A3' @(26,93,55,106,90,94,128,70,166,94,202,106,230,93,203,131,50,131)
    Add-GateFacet '18A19B' @(33,92,55,98,92,86,128,68,164,86,201,98,222,92,194,117,62,117)
    Add-GateFacet 'FFD57E' @(79,102,79,72,177,72,177,102)
    Add-GateFacet '832E27' @(87,96,87,77,169,77,169,96)
    Add-GateFacet 'FFE6A2' @(44,55,72,63,107,50,128,27,149,50,184,63,212,55,189,83,67,83)
    Add-GateFacet '6DE5C6' @(55,54,78,56,113,38,128,21,143,38,178,56,201,54,182,70,74,70)
    Add-GateFacet 'F55B38' @(37,138,50,128,64,138,64,161,50,171,37,161)
    Add-GateFacet 'F55B38' @(192,138,206,128,219,138,219,161,206,171,192,161)
    Add-GateFacet 'FFD67C' @(41,140,59,140,59,158,41,158)
    Add-GateFacet 'FFD67C' @(197,140,215,140,215,158,197,158)
    Add-GateFacet '81E4C7' @(28,212,53,196,203,196,228,212)
    Add-GateFacet '329491' @(48,225,65,217,191,217,208,225)
    $s=[IO.MemoryStream]::new()
    $bmp.Save($s,[Drawing.Imaging.ImageFormat]::Png)
    $bytes.Add($s.ToArray())
    foreach($element in @($s,$path,$bg,$canvas,$bmp)){ $element.Dispose() }
}
$writer=[IO.BinaryWriter]::new([IO.File]::Create((Join-Path $Directory 'Application.ico')))
try {
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]$sizes.Count)
    $offset=6+16*$sizes.Count
    for($k=0;$k -lt $sizes.Count;$k++){
        $d=[byte]($sizes[$k]%256)
        $writer.Write([byte[]]@($d,$d,0,0,1,0,32,0))
        $writer.Write([int]$bytes[$k].Length)
        $writer.Write([int]$offset)
        $offset+=$bytes[$k].Length
    }
    foreach($chunk in $bytes){$writer.Write($chunk)}
} finally { $writer.Dispose() }
