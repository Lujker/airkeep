# Generate the icon at build time using only Windows drawing primitives.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$frames = @(16,20,24,32,40,48,64,128,256)
$out = [IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot\..\build\pulse.ico"))
try {
    $out.Write([int16]0)
    $out.Write([int16]1)
    $out.Write([int16]$frames.Count)
    $offset = 6 + 16 * $frames.Count
    $images = [Collections.Generic.List[byte[]]]::new()
    foreach ($n in $frames) {
        $bmp = [Drawing.Bitmap]::new($n,$n)
        $g = [Drawing.Graphics]::FromImage($bmp)
        $g.SmoothingMode = 'AntiAlias'
        $g.ScaleTransform(($n/64),($n/64))
        # The two overlapping strokes have the same endpoints as the SVG mark.
        # A contrasting underlay keeps the 16px notification icon visible on any desktop.
        $left = [Drawing.Drawing2D.LinearGradientBrush]::new(
            [Drawing.Point]::new(30,5),[Drawing.Point]::new(9,57),
            [Drawing.Color]::FromArgb(55,215,255),[Drawing.Color]::FromArgb(0,107,237))
        $right = [Drawing.Drawing2D.LinearGradientBrush]::new(
            [Drawing.Point]::new(31,11),[Drawing.Point]::new(55,56),
            [Drawing.Color]::FromArgb(0,65,191),[Drawing.Color]::FromArgb(0,150,255))
        $outline = [Drawing.Pen]::new([Drawing.Color]::FromArgb(160,246,254,255),$(if($n -le 24){19}else{16}))
        $outline.StartCap = $outline.EndCap = 'Round'
        $g.DrawLine($outline,10,51,32,13)
        $g.DrawLine($outline,32,13,54,51)
        foreach($brush in @($right,$left)) {
            $pen = [Drawing.Pen]::new($brush,14)
            $pen.StartCap = $pen.EndCap = 'Round'
            $g.DrawLine($pen,32,13,$(if($brush -eq $left){10}else{54}),51)
            $pen.Dispose()
            $brush.Dispose()
        }
        $outline.Dispose()
        $buffer = [IO.MemoryStream]::new()
        $bmp.Save($buffer,[Drawing.Imaging.ImageFormat]::Png)
        $bytes = $buffer.ToArray()
        $images.Add($bytes)
        $out.Write([byte]($n%256))
        $out.Write([byte]($n%256))
        $out.Write([int16]0)
        $out.Write([int16]1)
        $out.Write([int16]32)
        $out.Write([int]$bytes.Length)
        $out.Write([int]$offset)
        $offset += $bytes.Length
        $buffer.Dispose()
        $g.Dispose()
        $bmp.Dispose()
    }
    foreach ($data in $images) { $out.Write($data) }
} finally { $out.Dispose() }
