#pragma once
#include "../common/common.h"

// The exact formulas (all 3 versions must use these, so outputs match bit for bit):
//   mean: integer sum of the pixel's values, then
//         background[p] = (float)sum / (float)fs.numFrames;
//   mask: float d = background[p] - (float)fs.at(p, f);
//         if (d < 0) d = -d;
//         masks[(size_t)p * fs.numFrames + f] = (d > (float)threshold) ? 255 : 0;

// Sets the number of OpenMP threads (from the <threads> argument)
void setThreadCount(int threads);

// Same meaning as the sequential version (must give identical results)
void computeBackground(const FrameSet& fs, float* background);
void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks);
