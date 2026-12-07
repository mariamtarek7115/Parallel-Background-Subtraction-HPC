#pragma once
#include "../common/common.h"

// background[p]               = mean of pixel p over all frames
void computeBackground(const FrameSet& fs, float* background);

// masks[p * numFrames + f]    = 255 if |background[p] - frame f pixel p| > TH, else 0
void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks);
