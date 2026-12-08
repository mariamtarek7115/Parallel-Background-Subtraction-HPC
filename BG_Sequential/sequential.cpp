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
//
//  Algorithm:
//    Step 1  B[p] = (frame_1[p] + frame_2[p] + ... + frame_M[p]) / M
//    Step 2  X[p] = |B[p] - frame_f[p]| > TH  ->  255 (foreground), else 0
//
//  Both loops go pixel by pixel (outer) and frame by frame (inner). With the
//  pixel-major layout, the M values of one pixel sit next to each other in
//  memory, so the inner loop reads memory in order (cache friendly).
//  Cost: O(numPixels * numFrames) for each step.
// ============================================================================
#include "sequential.h"

void computeBackground(const FrameSet& fs, float* background)
{
    const int numPixels = fs.numPixels();
    const int M = fs.numFrames;

    for (int p = 0; p < numPixels; p++)
    {
        // INTEGER sum of the M values of pixel p. Max 255 * M, so an
        // unsigned int is enough for any realistic M (up to ~16 million frames).
        // An integer sum is exact, so it doesn't matter in which order the
        // parallel versions add the values: the result is always the same.
        unsigned int sum = 0;
        const unsigned char* pixelHistory = fs.data + (size_t)p * M;  // = &fs.at(p, 0)
        for (int f = 0; f < M; f++)
            sum += pixelHistory[f];

        // One division at the end (exact formula from sequential.h)
        background[p] = (float)sum / (float)M;
    }
}

void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks)
{
    const int numPixels = fs.numPixels();
    const int M = fs.numFrames;
    const float th = (float)threshold;

    for (int p = 0; p < numPixels; p++)
    {
        const float b = background[p];
        const size_t base = (size_t)p * M;   // start of pixel p in data and masks

        for (int f = 0; f < M; f++)
        {
            // Exact formula from sequential.h: float difference, absolute value,
            // strictly greater than TH
            float d = b - (float)fs.data[base + f];   // same as fs.at(p, f)
            if (d < 0) d = -d;
            masks[base + f] = (d > th) ? 255 : 0;
        }
    }
}
