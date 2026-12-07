// ============================================================================
//  sequential.cpp  -  Mi writes the algorithm here
//  Compiled as native C++ (no /clr), so timings are real.
//
//  Data layout (see common.h):
//    fs.at(p, f)                  = gray value of pixel p in frame f
//    masks[p * fs.numFrames + f]  = output for pixel p in frame f
//
//  IMPORTANT: use the exact mean and mask formulas in sequential.h, so all
//  3 versions give bit-identical outputs.
// ============================================================================
#include "sequential.h"

void computeBackground(const FrameSet& fs, float* background)
{
    // TODO (Mi): per-pixel mean of all frames
    for (int p = 0; p < fs.numPixels(); p++)
        background[p] = 0.0f;
}

void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks)
{
    // TODO (Mi): 255 where |background[p] - fs.at(p, f)| > threshold, else 0
    (void)background;
    (void)threshold;
    for (int p = 0; p < fs.numPixels(); p++)
        for (int f = 0; f < fs.numFrames; f++)
            masks[(size_t)p * fs.numFrames + f] = 0;
}
