// ============================================================================
//  BG_MPI - main  (wired up by Mt; Lujayn writes the MPI work in mpi_bg.cpp)
//
//  Run from the BG_MPI folder (so the default ..\Data paths work), e.g.:
//    cd BG_MPI
//    mpiexec -n 4 ..\x64\Release\BG_MPI.exe ..\Data\Input\odd_50 30 4
//  (the process count comes from -n; the <threads> argument is ignored)
//
//  Only the root (rank 0) loads frames and saves results.
//  Data layout is pixel-major (see common.h), so a block of pixels together
//  with all their frames is ONE contiguous piece of fs.data:
//    pixels [start, start + count)  ->  fs.data + start * numFrames,
//                                       count * numFrames bytes
// ============================================================================
#include <mpi.h>
#include <iostream>
#include "../common/common.h"
#include "mpi_bg.h"

int main(int argc, char** argv)
{
    MPI_Init(&argc, &argv);

    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    Config cfg;
    // every rank parses the same args; only rank 0 prints messages
    bool ok = parseArgs(argc, argv, cfg, "mpi", rank != 0);
    if (!ok)
    {
        MPI_Finalize();
        return 1;
    }

    FrameSet fs;
    float*         background = nullptr;
    unsigned char* masks      = nullptr;

    int loaded = 1;
    if (rank == 0)
    {
        printConfig(cfg);
        std::cout << "[INFO] MPI processes: " << size << "\n";
        if (loadFrames(cfg.inputFolder, fs))
        {
            std::cout << "[INFO] Loaded " << fs.numFrames << " frames of "
                      << fs.width << "x" << fs.height << "\n";
            // "()" zero-fills, so the memory is already touched before timing
            background = new float[fs.numPixels()]();
            masks      = new unsigned char[fs.totalSize()]();
        }
        else
        {
            loaded = 0;
        }
    }

    // Stop every rank cleanly if the root couldn't load the frames
    MPI_Bcast(&loaded, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (!loaded)
    {
        MPI_Finalize();
        return 1;
    }

    // ---- One untimed warm-up run (same as the other versions) ----
    mpiCompute(fs, cfg.threshold, background, masks, rank, size);

    // ---- Timed part ----
    double totalMs = 0.0, bestMs = 1e300;
    for (int r = 0; r < cfg.repeats; r++)
    {
        MPI_Barrier(MPI_COMM_WORLD);   // everyone starts together
        Timer t;
        t.start();

        mpiCompute(fs, cfg.threshold, background, masks, rank, size);

        MPI_Barrier(MPI_COMM_WORLD);   // wait until everyone is done
        double ms = t.stopMs();
        totalMs += ms;
        if (ms < bestMs) bestMs = ms;
    }

    if (rank == 0)
    {
        std::cout << "[TIME] avg " << totalMs / cfg.repeats << " ms, best " << bestMs << " ms\n";
        saveResults(cfg.outputFolder, fs, background, masks);
        printResultLine(cfg, fs, size, totalMs / cfg.repeats, bestMs);

        delete[] background;
        delete[] masks;
        freeFrames(fs);
    }

    MPI_Finalize();
    return 0;
}
