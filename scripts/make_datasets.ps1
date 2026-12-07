# make_datasets.ps1
# Builds the project datasets from one folder of video frames.
# For every size x frame-count pair it picks evenly spaced frames,
# resizes them, and saves them as frame_0001.jpg, frame_0002.jpg, ...
#
# Usage (from the repo folder):
#   powershell -ExecutionPolicy Bypass -File scripts\make_datasets.ps1 -Source "C:\path\to\pedestrians\input"

param(
    [Parameter(Mandatory = $true)][string]$Source,
    [string]$Dest = "Data\Input"
)

Add-Type -AssemblyName System.Drawing

# Sizes (width, height) and frame counts to generate
$sizes = [ordered]@{
    small  = @(320, 240)
    medium = @(640, 480)
    large  = @(1280, 720)
    xlarge = @(1920, 1080)
    # Odd size on purpose: 601 rows / 1001 columns don't split evenly
    # across 2, 4 or 8 processes, so it tests MPI_Scatterv's uneven case
    odd    = @(1001, 601)
}
$counts = @(10, 50, 100)

# .NET needs full paths (its working folder is not PowerShell's)
$Source = (Resolve-Path $Source).Path
New-Item -ItemType Directory -Force -Path $Dest | Out-Null
$Dest = (Resolve-Path $Dest).Path

$files = @(Get-ChildItem -Path $Source -File |
    Where-Object { $_.Extension -match '^\.(jpg|jpeg|png|bmp)$' } |
    Sort-Object Name)

if ($files.Count -eq 0) {
    Write-Error "No images found in $Source"
    exit 1
}
Write-Host "Found $($files.Count) frames in $Source"

# JPEG encoder at quality 95
$jpegCodec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |
    Where-Object { $_.MimeType -eq 'image/jpeg' }
$encParams = New-Object System.Drawing.Imaging.EncoderParameters -ArgumentList 1
$encParams.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter -ArgumentList ([System.Drawing.Imaging.Encoder]::Quality), ([long]95)

foreach ($name in $sizes.Keys) {
    $w = $sizes[$name][0]
    $h = $sizes[$name][1]

    foreach ($m in $counts) {
        if ($m -gt $files.Count) {
            Write-Warning "Skipping ${name}_$m : only $($files.Count) frames available"
            continue
        }

        $outDir = Join-Path $Dest ("{0}_{1}" -f $name, $m)
        New-Item -ItemType Directory -Force -Path $outDir | Out-Null

        # Spread the chosen frames across the whole video
        $step = [math]::Floor($files.Count / $m)

        for ($i = 0; $i -lt $m; $i++) {
            $img = [System.Drawing.Image]::FromFile($files[$i * $step].FullName)
            $bmp = New-Object System.Drawing.Bitmap -ArgumentList $w, $h
            $g = [System.Drawing.Graphics]::FromImage($bmp)
            $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $g.DrawImage($img, 0, 0, $w, $h)

            $out = Join-Path $outDir ("frame_{0:D4}.jpg" -f ($i + 1))
            $bmp.Save($out, $jpegCodec, $encParams)

            $g.Dispose()
            $bmp.Dispose()
            $img.Dispose()
        }
        Write-Host "Created $outDir  ($m frames, ${w}x${h})"
    }
}

Write-Host "Done."
