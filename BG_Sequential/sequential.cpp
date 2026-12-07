// ============================================================================
//  sequential.cpp  -  Mi writes the algorithm here
//  Compiled as native C++ (no /clr), so timings are real.
//
//  Data layout (see common.h):
//    fs.at(p, f)                  = gray value of pixel p in frame f
//    masks[p * fs.numFrames + f]  = output for pixel p in frame f
//
//  IMPORTANT for exact (pixel-by-pixel) matching between the 3 versions:
//    sum the pixel's values as an INTEGER, then divide once:
//        background[p] = (float)sum / (float)fs.numFrames;
//    Omar and Lujayn must compute it the same way.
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
    for (size_t i = 0; i < fs.totalSize(); i++)
        masks[i] = 0;
}
