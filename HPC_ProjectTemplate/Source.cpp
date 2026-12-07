// ============================================================================
//  Foundation test program  (Mt)
//
//  1) Normal mode: checks the toolbox on one dataset
//       HPC_ProjectTemplate.exe [inputFolder] [TH] [threads] [outputFolder] [repeats]
//     - loads the frames, times a simple pass, saves first/last frame
//
//  2) Self-test mode: automatic PASS/FAIL checks of the toolbox
//       HPC_ProjectTemplate.exe --selftest [datasetFolder]
//     (default dataset: ..\Data\Input\odd_10). Exit code 0 = all passed.
// ============================================================================
#include <iostream>
#include <string>
#include <cstring>
#include "../common/common.h"

// ----------------------------------------------------------------------------
// Self-test
// ----------------------------------------------------------------------------
static int g_passed = 0, g_failed = 0;

static void check(bool ok, const std::string& name, const std::string& detail = "")
{
    if (ok) { g_passed++; std::cout << "  [PASS] " << name << "\n"; }
    else    { g_failed++; std::cout << "  [FAIL] " << name << (detail.empty() ? "" : "  (" + detail + ")") << "\n"; }
}

// Known test pattern: every pixel gets a different, predictable value
static unsigned char patternValue(int r, int c) { return (unsigned char)((r * 7 + c * 13) % 256); }

static int runSelfTest(const std::string& dataset)
{
    const std::string base = "..\\Data\\OutPut\\selftest";
    std::cout << "========================================\n"
              << " Foundation self-test\n"
              << " Dataset : " << dataset << "\n"
              << " Scratch : " << base << "\n"
              << "========================================\n";

    // --- Test 1: a known image survives save -> load exactly ------------------
    std::cout << "\n1. Save and reload a known image (odd size 37x23)\n";
    {
        const int W = 37, H = 23;
        unsigned char* img = new unsigned char[W * H];
        for (int r = 0; r < H; r++)
            for (int c = 0; c < W; c++)
                img[r * W + c] = patternValue(r, c);

        const std::string folder = joinPath(base, "pattern");
        check(saveImage(img, W, H, joinPath(folder, "frame_0001.png")), "saveImage writes a PNG");

        FrameSet fs;
        bool loaded = loadFrames(folder, fs);
        check(loaded, "loadFrames reads it back");
        if (loaded)
        {
            check(fs.width == W && fs.height == H && fs.numFrames == 1, "size is 37x23, 1 frame",
                  std::to_string(fs.width) + "x" + std::to_string(fs.height) + ", " + std::to_string(fs.numFrames) + " frames");
            int bad = 0;
            for (int p = 0; p < W * H && fs.width == W && fs.height == H; p++)
                if (fs.at(p, 0) != img[p]) bad++;
            check(bad == 0, "every pixel identical (lossless PNG + exact grayscale)",
                  std::to_string(bad) + " pixels differ");
        }
        freeFrames(fs);
        delete[] img;
    }

    // --- Test 2: real dataset survives save -> load exactly -------------------
    std::cout << "\n2. Load a real dataset, save every frame, reload, compare\n";
    {
        FrameSet a;
        bool loaded = loadFrames(dataset, a);
        check(loaded, "loads " + folderName(dataset));
        if (loaded)
        {
            const std::string folder = joinPath(base, "roundtrip_" + folderName(dataset));
            unsigned char* img = new unsigned char[a.numPixels()];
            bool allSaved = true;
            for (int f = 0; f < a.numFrames; f++)
            {
                extractFrame(a.data, a.numPixels(), a.numFrames, f, img);
                allSaved = saveImage(img, a.width, a.height,
                                     joinPath(folder, numberedName("frame_", f + 1, ".png"))) && allSaved;
            }
            check(allSaved, "saves all " + std::to_string(a.numFrames) + " frames");

            FrameSet b;
            bool reloaded = loadFrames(folder, b);
            check(reloaded, "reloads the saved frames");
            if (reloaded)
            {
                bool sameSize = (a.width == b.width && a.height == b.height && a.numFrames == b.numFrames);
                check(sameSize, "same size and frame count");
                size_t bad = 0;
                for (size_t i = 0; sameSize && i < a.totalSize(); i++)
                    if (a.data[i] != b.data[i]) bad++;
                check(sameSize && bad == 0, "every pixel of every frame identical",
                      std::to_string(bad) + " values differ");
            }
            freeFrames(b);
            delete[] img;

            // --- Test 3: pixel-major layout --------------------------------
            std::cout << "\n3. Pixel-major layout\n";
            int last = a.numFrames - 1;
            unsigned char* frame = new unsigned char[a.numPixels()];
            extractFrame(a.data, a.numPixels(), a.numFrames, last, frame);
            int bad = 0;
            for (int p = 0; p < a.numPixels(); p++)
                if (frame[p] != a.data[(size_t)p * a.numFrames + last]) bad++;
            check(bad == 0, "extractFrame(f) matches data[p * numFrames + f]");
            check(a.at(a.numPixels() - 1, last) == a.data[a.totalSize() - 1],
                  "last value of the array is the last pixel of the last frame");
            delete[] frame;
        }
        freeFrames(a);
    }

    // --- Test 4: errors are caught, not crashes -------------------------------
    std::cout << "\n4. Error handling (the [ERROR] lines below are expected)\n";
    {
        FrameSet fs;
        check(!loadFrames(joinPath(base, "does_not_exist"), fs), "missing folder -> returns false");
        check(fs.data == nullptr, "nothing left allocated after a failed load");

        // Two frames of different sizes must be rejected
        const std::string folder = joinPath(base, "mismatch");
        unsigned char small[4 * 4] = {0};
        unsigned char big[5 * 4] = {0};
        saveImage(small, 4, 4, joinPath(folder, "frame_0001.png"));
        saveImage(big, 5, 4, joinPath(folder, "frame_0002.png"));
        check(!loadFrames(folder, fs), "frames of different sizes -> returns false");
        check(fs.data == nullptr, "memory freed after the size-mismatch failure");
        freeFrames(fs);
    }

    // --- Test 5: saveResults (used by all 3 versions) -------------------------
    std::cout << "\n5. saveResults: background rounding, mask files, \"none\" (one [ERROR] line is expected)\n";
    {
        // 2x2 image, 2 frames. Background values test rounding and clamping.
        FrameSet fs;
        fs.width = 2; fs.height = 2; fs.numFrames = 2;
        const float bg[4] = { 0.4f, 0.5f, 254.6f, 300.0f };
        const unsigned char expectBg[4] = { 0, 1, 255, 255 };
        // pixel-major masks: masks[p * 2 + f]
        const unsigned char masks[8] = { 255, 0,   0, 255,   255, 255,   0, 0 };

        const std::string folder = joinPath(base, "results");
        check(saveResults(folder, fs, bg, masks), "saveResults returns true");

        // Folder sorted by name: background.png, mask_0001.png, mask_0002.png
        FrameSet r;
        bool loaded = loadFrames(folder, r);
        check(loaded && r.numFrames == 3 && r.width == 2 && r.height == 2,
              "writes background.png + mask_0001.png + mask_0002.png",
              loaded ? std::to_string(r.numFrames) + " images found" : "load failed");
        if (loaded && r.numFrames == 3 && r.width == 2 && r.height == 2)
        {
            bool bgOk = true, maskOk = true;
            for (int p = 0; p < 4; p++)
            {
                if (r.at(p, 0) != expectBg[p]) bgOk = false;
                for (int f = 0; f < 2; f++)
                    if (r.at(p, 1 + f) != masks[p * 2 + f]) maskOk = false;
            }
            check(bgOk, "background rounded and clamped: 0.4->0, 0.5->1, 254.6->255, 300->255");
            check(maskOk, "every mask pixel saved in the right file and position");
        }
        freeFrames(r);

        check(saveResults("none", fs, bg, masks), "\"none\" returns true");
        FrameSet n;
        check(!loadFrames("none", n), "\"none\" writes nothing (no 'none' folder)");
        freeFrames(n);
    }

    // --- Test 6: arguments -----------------------------------------------------
    std::cout << "\n6. Argument parsing\n";
    {
        Config cfg;
        char a0[] = "prog", a1[] = "..\\Data\\Input\\large_50", a2[] = "40", a3[] = "8",
             a4[] = "none", a5[] = "3", bad[] = "300";
        char* good[] = { a0, a1, a2, a3, a4, a5 };
        bool ok = parseArgs(6, good, cfg, "test");
        check(ok && cfg.threshold == 40 && cfg.numWorkers == 8 && cfg.repeats == 3,
              "reads TH, threads and repeats");
        check(ok && isNoSave(cfg.outputFolder), "\"none\" switches saving off");

        char* noOut[] = { a0, a1 };
        bool ok2 = parseArgs(2, noOut, cfg, "seq");
        check(ok2 && cfg.outputFolder == "..\\Data\\OutPut\\large_50_seq", "default output folder",
              cfg.outputFolder);

        char* wrongQuiet[] = { a0, a1, bad };
        check(!parseArgs(3, wrongQuiet, cfg, "test", true), "quiet mode still rejects bad input (prints nothing)");

        std::cout << "  (the [ERROR] and usage text below are expected)\n";
        char* wrong[] = { a0, a1, bad };
        check(!parseArgs(3, wrong, cfg, "test"), "TH = 300 is rejected");
    }

    // --- Summary ----------------------------------------------------------------
    std::cout << "\n========================================\n"
              << " " << g_passed << " passed, " << g_failed << " failed\n"
              << (g_failed == 0 ? " ALL TESTS PASSED\n" : " SOME TESTS FAILED\n")
              << "========================================\n";
    return g_failed == 0 ? 0 : 1;
}

// ----------------------------------------------------------------------------
// Normal mode
// ----------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if (argc >= 2 && std::strcmp(argv[1], "--selftest") == 0)
        return runSelfTest(argc >= 3 ? argv[2] : "..\\Data\\Input\\odd_10");

    Config cfg;
    if (!parseArgs(argc, argv, cfg, "test")) return 1;
    printConfig(cfg);

    // ---- Load (not part of the algorithm timing) ----
    Timer loadTimer;
    loadTimer.start();
    FrameSet fs;
    if (!loadFrames(cfg.inputFolder, fs)) return 1;
    double loadMs = loadTimer.stopMs();

    std::cout << "[INFO] Loaded " << fs.numFrames << " frames of "
              << fs.width << "x" << fs.height << " in " << loadMs << " ms ("
              << fs.totalSize() / (1024.0 * 1024.0) << " MB in memory)\n";

    // ---- Timed demo pass: average brightness of every pixel in every frame ----
    // (demo only: this loop is in a C++/CLI file, so it is slower than the
    //  native algorithm files - don't compare its time with the real versions)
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
    if (isNoSave(cfg.outputFolder))
    {
        std::cout << "[INFO] Output folder is 'none': nothing saved.\n";
    }
    else
    {
        unsigned char* img = new unsigned char[fs.numPixels()];
        extractFrame(fs.data, fs.numPixels(), fs.numFrames, 0, img);
        saveImage(img, fs.width, fs.height, joinPath(cfg.outputFolder, "first_frame.png"));
        extractFrame(fs.data, fs.numPixels(), fs.numFrames, fs.numFrames - 1, img);
        saveImage(img, fs.width, fs.height, joinPath(cfg.outputFolder, "last_frame.png"));
        delete[] img;
        std::cout << "[INFO] Saved first_frame.png and last_frame.png to " << cfg.outputFolder << "\n";
    }

    printResultLine(cfg, fs, 1, totalMs / cfg.repeats, bestMs);

    freeFrames(fs);
    return 0;
}
