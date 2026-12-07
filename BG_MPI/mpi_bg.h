#pragma once
#include "../common/common.h"

// Called by EVERY rank inside the timed part.
//   fsRoot, background, masks are only valid on rank 0 (the root).
//   On return, rank 0 must hold the full background and masks
//   (same meaning and layout as the sequential version).
void mpiCompute(const FrameSet& fsRoot, int threshold,
                float* background, unsigned char* masks,
                int rank, int size);
