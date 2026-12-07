// ============================================================================
//  BG_Sequential - main  (already wired up by Mt; Mi only edits sequential.cpp)
//
//  Flow: arguments -> load frames -> [timed] background + masks -> save
// ============================================================================
#include <iostream>
#include "../common/common.h"
#include "sequential.h"

int main(int argc, char** argv)
{
    Config cfg;
    if (!parseArgs(argc, argv, cfg, "seq")) return 1;
    printConfig(cfg);

    FrameSet fs;
    if (!loadFrames(cfg.inputFolder, fs)) return 1;
    std::cout << "[INFO] Loaded " << fs.numFrames << " frames of "
              << fs.width << "x" << fs.height << "\n";

    // "()" zero-fills, so the memory is already touched before timing
    // (same in all 3 versions, keeps the comparison fair)
    float*         background = new float[fs.numPixels()]();
    unsigned char* masks      = new unsigned char[fs.totalSize()]();

    // ---- One untimed warm-up run (caches, page mapping, thread pool) ----
    computeBackground(fs, background);
    computeMasks(fs, background, cfg.threshold, masks);

    // ---- Timed part: ONLY the algorithm ----
    double totalMs = 0.0, bestMs = 1e300;
    for (int r = 0; r < cfg.repeats; r++)
    {
        Timer t;
        t.start();
        computeBackground(fs, background);
        computeMasks(fs, background, cfg.threshold, masks);
        double ms = t.stopMs();
        totalMs += ms;
        if (ms < bestMs) bestMs = ms;
    }
    std::cout << "[TIME] avg " << totalMs / cfg.repeats << " ms, best " << bestMs << " ms\n";

    saveResults(cfg.outputFolder, fs, background, masks);
    printResultLine(cfg, fs, 1, totalMs / cfg.repeats, bestMs);

    delete[] background;
    delete[] masks;
    freeFrames(fs);
    return 0;
}
