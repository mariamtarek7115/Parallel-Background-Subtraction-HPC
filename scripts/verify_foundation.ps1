# verify_foundation.ps1
# Checks every item from the foundation reviews and prints PASS / FAIL.
# Changes nothing except build outputs (x64\Release) and Data\OutPut\selftest (both ignored by Git).
#
# Usage (from the repo folder):
#   powershell -ExecutionPolicy Bypass -File scripts\verify_foundation.ps1

$root = Split-Path $PSScriptRoot -Parent
Set-Location $root

$script:pass = 0
$script:fail = 0

function Check([string]$name, [bool]$ok) {
    if ($ok) { Write-Host "  [PASS] $name" -ForegroundColor Green; $script:pass++ }
    else     { Write-Host "  [FAIL] $name" -ForegroundColor Red;   $script:fail++ }
}

function Has([string]$file, [string]$text) {
    return [bool](Select-String -Path $file -SimpleMatch -Pattern $text -Quiet)
}

Write-Host ""
Write-Host "Repo: $root"

# ---------------------------------------------------------------------------
Write-Host "`n1. Files in place"
Check "4 personal guides exist" ((Test-Path BG_Sequential\README.md) -and (Test-Path BG_OpenMP\README.md) -and (Test-Path BG_MPI\README.md) -and (Test-Path benchmark\README.md))
Check "FOUNDATION_README.md points to the guides" (Has FOUNDATION_README.md 'benchmark/README.md')
Check "Data\Input\test.png removed" (-not (Test-Path Data\Input\test.png))
Check "17 dataset folders in Data\Input" ((Get-ChildItem Data\Input -Directory).Count -eq 17)
Check "native_50 has 50 frames" ((Get-ChildItem Data\Input\native_50 -File -Filter *.jpg).Count -eq 50)
Check "native_50_groundtruth has 50 masks" ((Get-ChildItem Data\Input\native_50_groundtruth -File -Filter *.png).Count -eq 50)

# ---------------------------------------------------------------------------
Write-Host "`n2. Review findings"
$formula = '(d > (float)threshold) ? 255 : 0'
Check "Exact mask formula in README + all 3 headers" ((Has FOUNDATION_README.md $formula) -and (Has BG_Sequential\sequential.h $formula) -and (Has BG_OpenMP\openmp_bg.h $formula) -and (Has BG_MPI\mpi_bg.h $formula))

$warm = 'untimed warm-up'
Check "Warm-up run in all 3 mains" ((Has BG_Sequential\main.cpp $warm) -and (Has BG_OpenMP\main.cpp $warm) -and (Has BG_MPI\main.cpp $warm))

$zero = 'new unsigned char[fs.totalSize()]()'
Check "Zero-filled allocation in all 3 mains" ((Has BG_Sequential\main.cpp $zero) -and (Has BG_OpenMP\main.cpp $zero) -and (Has BG_MPI\main.cpp $zero))

Check "OpenMP stub uses int loops (no size_t loop)" (-not (Has BG_OpenMP\openmp_bg.cpp 'size_t i = 0'))
Check "MPI: only rank 0 prints arguments" (Has BG_MPI\main.cpp 'rank != 0')
Check "MPI main.cpp line 6 uses x64\Release" ((Get-Content BG_MPI\main.cpp)[5] -match 'x64\\Release')
Check "MPI header: runs once for warm-up, then timed" (Has BG_MPI\mpi_bg.h 'once untimed (warm-up)')
Check "MPI TODO lists requirements only (no step list)" ((-not (Has BG_MPI\mpi_bg.cpp 'MPI_Bcast')) -and (Has BG_MPI\mpi_bg.cpp 'Requirements (from the project description)'))
Check "Out-of-memory (std::bad_alloc) is caught" (Has common\image_io.cpp 'std::bad_alloc')
Check "Console subsystem in all 16 configurations" ((Select-String -Path BG_Sequential\*.vcxproj, BG_OpenMP\*.vcxproj, BG_MPI\*.vcxproj, HPC_ProjectTemplate\*.vcxproj -SimpleMatch -Pattern '<SubSystem>Console</SubSystem>').Count -eq 16)
Check "README: run-from-project-folder rule" (Has FOUNDATION_README.md 'Always run from your project folder')
Check "README: mentions Source.cpp uses C++/CLI" (Has FOUNDATION_README.md "test program's ``Source.cpp``")
Check "README: self-test count is 26" (Has FOUNDATION_README.md '26 automatic checks')

# ---------------------------------------------------------------------------
Write-Host "`n3. Build (Release x64) and self-test"
$msb = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
if (-not $msb) {
    Check "MSBuild found" $false
} else {
    & $msb HPC_ProjectTemplate.sln "/t:HPC_ProjectTemplate;BG_Sequential;BG_OpenMP" /p:Configuration=Release /p:Platform=x64 /v:quiet /nologo | Out-Host
    Check "HPC_ProjectTemplate, BG_Sequential, BG_OpenMP build" ($LASTEXITCODE -eq 0)

    Push-Location HPC_ProjectTemplate
    $out = (& ..\x64\Release\HPC_ProjectTemplate.exe --selftest 2>&1) -join "`n"
    $code = $LASTEXITCODE
    Pop-Location
    Check "Self-test: 26 passed, 0 failed" (($out -match '26 passed, 0 failed') -and ($code -eq 0))
}

# ---------------------------------------------------------------------------
Write-Host "`n4. Git: nothing that shouldn't be pushed"
$tracked = git ls-files
Check "No .vs / x64 / Debug / Release files tracked" (-not ($tracked | Where-Object { $_ -match '(^|/)(\.vs|x64|Debug|Release)/' }))
Check "No Data/OutPut results tracked (only .gitkeep)" (-not ($tracked | Where-Object { $_ -match '^Data/OutPut/' -and $_ -ne 'Data/OutPut/.gitkeep' }))

Write-Host "`n   git status (short):"
git status --short | Select-Object -First 40 | ForEach-Object { Write-Host "     $_" }

# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "========================================"
Write-Host " $($script:pass) passed, $($script:fail) failed"
if ($script:fail -eq 0) { Write-Host " ALL CHECKS PASSED" -ForegroundColor Green }
else                    { Write-Host " SOME CHECKS FAILED" -ForegroundColor Red }
Write-Host "========================================"
