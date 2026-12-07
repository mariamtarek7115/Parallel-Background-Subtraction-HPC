#pragma once
#include "../common/common.h"

// Sets the number of OpenMP threads (from the <threads> argument)
void setThreadCount(int threads);

// Same meaning as the sequential version (must give identical results)
void computeBackground(const FrameSet& fs, float* background);
void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks);
