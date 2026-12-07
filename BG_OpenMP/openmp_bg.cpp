// ============================================================================
//  openmp_bg.cpp  -  Omar writes the OpenMP version here
//  Compiled as native C++ with /openmp (no /clr), so timings are real.
//
//  Data layout (see common.h):
//    fs.at(p, f)                  = gray value of pixel p in frame f
//    masks[p * fs.numFrames + f]  = output for pixel p in frame f
//
//  Results must match the sequential version exactly: sum each pixel as an
//  INTEGER, then background[p] = (float)sum / (float)fs.numFrames;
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
    for (size_t i = 0; i < fs.totalSize(); i++)
        masks[i] = 0;
}
