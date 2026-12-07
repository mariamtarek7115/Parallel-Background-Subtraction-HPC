# make_datasets.ps1
# Builds the project datasets from one folder of video frames.
# For every size x frame-count pair it picks evenly spaced frames,
# resizes them, and saves them as frame_0001.jpg, frame_0002.jpg, ...
#
# It also builds native_50 + native_50_groundtruth: 50 frames at the ORIGINAL
# size (copied byte-for-byte, no resizing) with CDnet's matching ground-truth
# masks, so results can be scored (precision / recall / F-measure).
#
# Usage (from the repo folder):
#   powershell -ExecutionPolicy Bypass -File scripts\make_datasets.ps1 -Source "C:\path\to\pedestrians\input"
#   add -NativeOnly to build only the native_50 sets (keeps the 15 others untouched)

param(
    [Parameter(Mandatory = $true)][string]$Source,
    [string]$Dest = "Data\Input",
    [switch]$NativeOnly
)

# Stop at the first error instead of repeating it
$ErrorActionPreference = "Stop"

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

if (-not (Test-Path -Path $Source -PathType Container)) {
    Write-Host "Source folder not found: $Source" -ForegroundColor Red
    Write-Host "Point -Source at the 'input' folder that holds in000001.jpg, in000002.jpg, ..."
    exit 1
}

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

if (-not $NativeOnly) {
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
}

# ---------------------------------------------------------------------------
# native_50 + native_50_groundtruth (original size, for quality scoring)
# ---------------------------------------------------------------------------
$videoRoot = Split-Path $Source -Parent
$gtDir     = Join-Path $videoRoot "groundtruth"
$roiFile   = Join-Path $videoRoot "temporalROI.txt"

if ((Test-Path $gtDir) -and (Test-Path $roiFile)) {
    # temporalROI.txt holds "first last": the frame numbers that have ground truth
    $roi   = (Get-Content $roiFile -Raw).Trim() -split '\s+'
    $first = [int]$roi[0]
    $last  = [int]$roi[1]
    $n     = 50
    $span  = $last - $first + 1

    $nativeDir = Join-Path $Dest "native_$n"
    $nativeGt  = Join-Path $Dest "native_${n}_groundtruth"
    New-Item -ItemType Directory -Force -Path $nativeDir | Out-Null
    New-Item -ItemType Directory -Force -Path $nativeGt  | Out-Null

    $used = @()
    for ($i = 0; $i -lt $n; $i++) {
        $idx = [int]($first + [math]::Floor($i * $span / $n))
        $src = Join-Path $Source ("in{0:D6}.jpg" -f $idx)
        $gt  = Join-Path $gtDir  ("gt{0:D6}.png" -f $idx)
        if (-not (Test-Path $src) -or -not (Test-Path $gt)) {
            Write-Warning "Missing frame or ground truth for frame $idx - native set not finished"
            break
        }
        Copy-Item $src (Join-Path $nativeDir ("frame_{0:D4}.jpg" -f ($i + 1))) -Force
        Copy-Item $gt  (Join-Path $nativeGt  ("gt_{0:D4}.png"   -f ($i + 1))) -Force
        $used += $idx
    }

    @(
        "CDnet 2014 ground truth for native_$n (same order as frame_0001.jpg ...)",
        "gt_0001.png matches frame_0001.jpg, and so on.",
        "",
        "Pixel values:",
        "  0   = static (background)",
        "  50  = hard shadow",
        "  85  = outside the region of interest (ignore)",
        "  170 = unknown motion (ignore)",
        "  255 = motion (foreground)",
        "",
        "Original CDnet frame numbers used: $($used -join ', ')"
    ) | Set-Content -Encoding utf8 (Join-Path $nativeGt "README.txt")

    Write-Host "Created $nativeDir  ($($used.Count) frames, original size)"
    Write-Host "Created $nativeGt  (matching ground truth)"
}
else {
    Write-Warning "No groundtruth folder / temporalROI.txt next to '$Source' - native set skipped"
}

Write-Host "Done."
