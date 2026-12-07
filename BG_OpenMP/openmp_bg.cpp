// ============================================================================
//  openmp_bg.cpp  -  Omar writes the OpenMP version here
//  Compiled as native C++ with /openmp (no /clr), so timings are real.
//
//  Data layout (see common.h):
//    fs.at(p, f)                  = gray value of pixel p in frame f
//    masks[p * fs.numFrames + f]  = output for pixel p in frame f
//
//  Results must match the sequential version exactly: use the mean and mask
//  formulas in openmp_bg.h.
//
//  Static vs dynamic: "#pragma omp parallel for schedule(runtime)" lets you
//  pick the schedule without rebuilding, e.g. in PowerShell:
//      $env:OMP_SCHEDULE = "dynamic,1024"   (or "static")
//
//  Tip: loop variables used with "#pragma omp parallel for" must be signed
//  ints (MSVC supports OpenMP 2.0).
// ============================================================================
#include "openmp_bg.h"
#include <omp.h>

void setThreadCount(int threads)
{
    omp_set_num_threads(threads);
}

void computeBackground(const FrameSet& fs, float* background)
{
    // TODO (Omar): parallel per-pixel mean
    for (int p = 0; p < fs.numPixels(); p++)
        background[p] = 0.0f;
}

void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks)
{
    // TODO (Omar): parallel mask
    (void)background;
    (void)threshold;
    for (int p = 0; p < fs.numPixels(); p++)
        for (int f = 0; f < fs.numFrames; f++)
            masks[(size_t)p * fs.numFrames + f] = 0;
}
