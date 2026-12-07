// ============================================================================
//  mpi_bg.cpp  -  Lujayn writes the MPI version here
//  Compiled as native C++ (no /clr), so timings are real.
//
//  Pixel-major layout (see common.h): pixels [start, start + count) together
//  with all their frames are ONE contiguous block of fsRoot.data:
//      offset = start * numFrames,  length = count * numFrames   (bytes)
//
//  Results must match the sequential version exactly: use the mean and mask
//  formulas in mpi_bg.h.
// ============================================================================
#include "mpi_bg.h"
#include <mpi.h>

void mpiCompute(const FrameSet& fsRoot, int threshold,
                float* background, unsigned char* masks,
                int rank, int size)
{
    // TODO (Lujayn): implement the MPI version.
    // Requirements (from the project description):
    //  - Distribute the pixels with MPI_Scatterv; it must work when the
    //    pixel count doesn't divide evenly (test with the odd_ datasets)
    //  - Each process computes its local mean and mask
    //  - Collect the results on rank 0 with MPI_Gatherv
    //  - Only rank 0 has valid fsRoot / background / masks (see mpi_bg.h)
    (void)fsRoot;
    (void)threshold;
    (void)background;
    (void)masks;
    (void)rank;
    (void)size;
}
