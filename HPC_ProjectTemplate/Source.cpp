// ============================================================================
//  Foundation test  (Mt)
//
//  Checks that the shared toolbox works:
//    - reads the arguments
//    - loads a whole folder of frames (grayscale, pixel-major)
//    - times a simple pass over all pixels with the shared Timer
//    - saves the first and last frame as PNG
//
//  Run with F5 (defaults to ..\Data\Input\small_10), or with arguments:
//    HPC_ProjectTemplate.exe ..\Data\Input\xlarge_100 30 4
// ============================================================================
#include <iostream>
#include "../common/common.h"

int main(int argc, char** argv)
{
    Config cfg;
    if (!parseArgs(argc, argv, cfg, "test")) return 1;
    printConfig(cfg);

    // ---- Load (not timed as part of the algorithm) ----
    Timer loadTimer;
    loadTimer.start();
    FrameSet fs;
    if (!loadFrames(cfg.inputFolder, fs)) return 1;
    double loadMs = loadTimer.stopMs();

    std::cout << "[INFO] Loaded " << fs.numFrames << " frames of "
              << fs.width << "x" << fs.height << " in " << loadMs << " ms ("
              << fs.totalSize() / (1024.0 * 1024.0) << " MB in memory)\n";

    // ---- Timed demo pass: average brightness of every pixel in every frame ----
    double totalMs = 0.0, bestMs = 1e300;
    double avgBrightness = 0.0;
    for (int r = 0; r < cfg.repeats; r++)
    {
        Timer t;
        t.start();
        unsigned long long sum = 0;
        size_t n = fs.totalSize();
        for (size_t i = 0; i < n; i++) sum += fs.data[i];
        avgBrightness = (double)sum / (double)n;
        double ms = t.stopMs();
        totalMs += ms;
        if (ms < bestMs) bestMs = ms;
    }
    std::cout << "[INFO] Average brightness: " << avgBrightness << "\n";
    std::cout << "[TIME] avg " << totalMs / cfg.repeats << " ms, best " << bestMs << " ms\n";

    // ---- Save first and last frame ----
    unsigned char* img = new unsigned char[fs.numPixels()];
    extractFrame(fs.data, fs.numPixels(), fs.numFrames, 0, img);
    saveImage(img, fs.width, fs.height, joinPath(cfg.outputFolder, "first_frame.png"));
    extractFrame(fs.data, fs.numPixels(), fs.numFrames, fs.numFrames - 1, img);
    saveImage(img, fs.width, fs.height, joinPath(cfg.outputFolder, "last_frame.png"));
    delete[] img;
    std::cout << "[INFO] Saved first_frame.png and last_frame.png to " << cfg.outputFolder << "\n";

    printResultLine(cfg, fs, 1, totalMs / cfg.repeats, bestMs);

    freeFrames(fs);
    return 0;
}
