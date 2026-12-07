// ============================================================================
//  mpi_bg.cpp  -  Lujayn writes the MPI version here
//  Compiled as native C++ (no /clr), so timings are real.
//
//  Pixel-major layout (see common.h): pixels [start, start + count) together
//  with all their frames are ONE contiguous block of fsRoot.data:
//      offset = start * numFrames,  length = count * numFrames   (bytes)
//
//  Results must match the sequential version exactly: sum each pixel as an
//  INTEGER, then background[p] = (float)sum / (float)numFrames;
// ============================================================================
#include "mpi_bg.h"
#include <mpi.h>

void mpiCompute(const FrameSet& fsRoot, int threshold,
                float* background, unsigned char* masks,
                int rank, int size)
{
    // TODO (Lujayn):
    //  1. MPI_Bcast width, height, numFrames from rank 0
    //  2. Split numPixels across 'size' ranks (must work when it doesn't
    //     divide evenly - test with the odd_ datasets, 1001x601)
    //  3. MPI_Scatterv the pixel blocks of fsRoot.data
    //  4. Each rank: local mean + local mask
    //  5. MPI_Gatherv background and masks back to rank 0
    (void)fsRoot;
    (void)threshold;
    (void)background;
    (void)masks;
    (void)rank;
    (void)size;
}
