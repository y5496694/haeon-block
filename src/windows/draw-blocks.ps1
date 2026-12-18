# Regenerate the Windows icon directly from its vector paths. Run with PowerShell on Windows.
using namespace System.Windows
using namespace System.Windows.Media
using namespace System.Windows.Media.Imaging
using namespace System.IO
param([string]$Preview)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName PresentationCore,WindowsBase

function New-Ramp([string]$top, [string]$bottom, [double]$angle=90) {
    return [LinearGradientBrush]::new([Color]$top, [Color]$bottom, $angle)
}
function Paint-Shape([string]$curve, [Brush]$paint, [Pen]$edge=$null) {
    $ctx.DrawGeometry($paint, $edge, [Geometry]::Parse($curve))
}
function Paint-Peg([double]$cx,[double]$cy) {
    $ctx.PushTransform([TranslateTransform]::new($cx,$cy))
    if (!$micro) {
        $ctx.DrawEllipse([Brush]'#B6E17112',$null,[Point]::new(3,17),26,12)
    }
    Paint-Shape 'M-24 0 L-24 14 A24 11 0 0 0 24 14 L24 0Z' (New-Ramp '#FFBB25' '#DC480A' 0)
    $ctx.DrawEllipse((New-Ramp '#FFFFC1' '#FFD348'),$pegRim,[Point]::new(0,0),24,11)
    if (!$micro) { Paint-Shape 'M-20 1 C-18 -11 10 -11 18 -4 Q-6 -10 -20 1Z' '#FFFFF1' }
    $ctx.Pop()
}
function New-Face([int]$size) {
    $micro = $size -le 24
    $ink = [Pen]::new([Brush]'#092036', $(if ($micro) {10} else {6}))
    $ink.LineJoin = [PenLineJoin]::Round
    $pegRim = [Pen]::new([Brush]'#E6880B', $(if ($micro) {4} else {2.2}))
    $visual = [DrawingVisual]::new()
    $ctx = $visual.RenderOpen()
    $ctx.PushTransform([ScaleTransform]::new($size / 256, $size / 256))
    # Lower locking plate, with a continuous dark lip around both pieces.
    Paint-Shape 'M10 147 L246 147 L246 189 Q246 198 236 203 L139 245 Q128 250 117 245 L20 203 Q10 198 10 189Z' (New-Ramp '#1BF6DB' '#00C3CF' 65) $ink
    Paint-Shape 'M128 180 H243 V190 Q243 197 234 201 L137 242 L128 245Z' (New-Ramp '#05AAB7' '#005B9B' 24)
    if (!$micro) { Paint-Shape 'M15 171 L128 219 L239 171 L239 182 L128 231 L15 182Z' '#086C89' }
    # A chunky amber four-peg brick.
    $body = 'M10 72 Q10 64 20 60 L117 17 Q128 13 139 17 L236 60 Q246 64 246 72 L246 157 Q246 165 236 170 L139 212 Q128 217 117 212 L20 170 Q10 165 10 157Z'
    Paint-Shape $body (New-Ramp '#FFB320' '#FF5B11' 70)
    Paint-Shape 'M128 119 L246 67 V157 Q246 165 236 170 L139 212 Q133 215 128 215Z' (New-Ramp '#F75519' '#B72414' 80)
    Paint-Shape 'M10 67 L117 17 Q128 13 139 17 L246 67 L138 116 Q128 121 118 116Z' (New-Ramp '#FFF985' '#FFC21B' 72)
    if (!$micro) {
        Paint-Shape 'M11 66 L119 112 Q128 116 137 112 L245 66 L245 71 L137 120 Q128 124 119 120 L11 71Z' '#FFF79A'
        Paint-Shape 'M124 120 L131 119 L131 214 L124 214Z' '#FFAC29'
        Paint-Shape 'M141 129 L234 87 L234 99 L141 157Z' '#30FFDE85'
        Paint-Shape 'M15 78 L21 81 V159 L15 156Z' '#FFCC48'
    }
    Paint-Shape $body $null $ink
    Paint-Peg 128 22
    Paint-Peg 71 47
    Paint-Peg 185 47
    Paint-Peg 128 73
    # Project the initial onto the front face.
    $letter = 'M36 93 L55 101 V124 L84 137 V114 L103 122 V188 L84 180 V155 L55 142 V167 L36 159Z'
    if (!$micro) {
        $ctx.PushTransform([TranslateTransform]::new(1,5))
        Paint-Shape $letter '#C94213'
        $ctx.Pop()
    }
    Paint-Shape $letter '#FFFDF1'
    $ctx.Pop()
    $ctx.Close()
    $surface = [RenderTargetBitmap]::new($size, $size, 96, 96, [PixelFormats]::Pbgra32)
    $surface.Render($visual)
    $codec = [PngBitmapEncoder]::new()
    $codec.Frames.Add([BitmapFrame]::Create($surface))
    $stream = [MemoryStream]::new()
    $codec.Save($stream)
    return ,$stream.ToArray()
}
$sizes = @(16,20,24,28,32,40,48,64,96,128,256)
$payload = [MemoryStream]::new()
$header = [MemoryStream]::new()
$writer = [BinaryWriter]::new($header)
$writer.Write([uint16]0)
$writer.Write([uint16]1)
$writer.Write([uint16]$sizes.Count)
foreach ($n in $sizes) {
    $frame = New-Face $n
    if ($Preview) { [File]::WriteAllBytes((Join-Path $Preview "blocks-$n.png"),$frame) }
    $writer.Write([byte]($n % 256))
    $writer.Write([byte]($n % 256))
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]32)
    $writer.Write([uint32]$frame.Length)
    $writer.Write([uint32](6 + 16*$sizes.Count + $payload.Length))
    $payload.Write($frame,0,$frame.Length)
}
$payload.WriteTo($header)
[File]::WriteAllBytes((Join-Path $PSScriptRoot "blocks.ico"),$header.ToArray())
