#pragma once
#include "../common/common.h"

// (In MPI, read fs.numFrames / fs.at(p, f) below as your LOCAL equivalents:
//  fsRoot is empty on ranks other than 0. Same formulas, same results.)
// The exact formulas (all 3 versions must use these, so outputs match bit for bit):
//   mean: integer sum of the pixel's values, then
//         background[p] = (float)sum / (float)fs.numFrames;
//   mask: float d = background[p] - (float)fs.at(p, f);
//         if (d < 0) d = -d;
//         masks[(size_t)p * fs.numFrames + f] = (d > (float)threshold) ? 255 : 0;

// Called by EVERY rank: once untimed (warm-up), then 'repeats' times timed.
//   So it must not keep state between calls, and must free what it allocates.
//   fsRoot, background, masks are only valid on rank 0 (the root).
//   On return, rank 0 must hold the full background and masks
//   (same meaning and layout as the sequential version).
void mpiCompute(const FrameSet& fsRoot, int threshold,
                float* background, unsigned char* masks,
                int rank, int size);
