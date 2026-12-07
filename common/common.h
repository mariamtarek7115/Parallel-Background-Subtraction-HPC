// ============================================================================
//  common.h  -  Shared foundation for all 3 versions (Sequential, OpenMP, MPI)
//  Owner: Mt
//
//  What's in here:
//    1. FrameSet      - all M grayscale frames in ONE array
//    2. Image I/O     - loadFrames(), saveImage(), saveResults()
//    3. Arguments     - parseArgs(), printConfig()
//    4. Timer         - Timer class + printResultLine() for benchmarking
//
//  Plain C++ only (no C++/CLI types), so it can be included from any file.
//
//  Thread safety: call loadFrames / saveImage / saveResults only from ONE
//  thread (never inside an OpenMP parallel region) and only on MPI rank 0.
//
//  Size limits: index with (size_t)p * numFrames + f (as fs.at() does) so
//  large datasets don't overflow an int. MPI counts are int, so one buffer
//  must stay below 2^31 bytes (about 1000 frames at 1920x1080).
// ============================================================================
#pragma once

#include <string>
#include <cstddef>

// ----------------------------------------------------------------------------
// 1. FrameSet
// ----------------------------------------------------------------------------
//  MEMORY LAYOUT (pixel-major):
//
//      data[p * numFrames + f]  =  gray value (0-255) of pixel p in frame f
//      p = row * width + col
//
//  So all M values of pixel 0 come first, then all M values of pixel 1, ...
//
//      [ p0f0 p0f1 ... p0f(M-1) | p1f0 p1f1 ... p1f(M-1) | ... ]
//
//  Why: every pixel's history is contiguous, so
//    - the per-pixel mean is one tight loop,
//    - OpenMP can split the pixel loop directly,
//    - MPI can give each process a block of pixels with ONE MPI_Scatterv
//      (send counts/displacements = numPixelsForRank * numFrames).
//
//  The masks use the SAME layout: masks[p * numFrames + f].
// ----------------------------------------------------------------------------
struct FrameSet
{
    unsigned char* data = nullptr;
    int width = 0;
    int height = 0;
    int numFrames = 0;

    int    numPixels() const { return width * height; }
    size_t totalSize() const { return (size_t)width * height * numFrames; }

    // Value of pixel p in frame f
    unsigned char at(int p, int f) const { return data[(size_t)p * numFrames + f]; }
};

// ----------------------------------------------------------------------------
// 2. Image I/O   (implemented in image_io.cpp, the only C++/CLI file)
// ----------------------------------------------------------------------------

// Loads every .jpg/.jpeg/.png/.bmp in 'folder' (sorted by name), converts each
// to grayscale with gray = (R + G + B) / 3, and fills 'out' (pixel-major).
// maxFrames = 0 means "all frames in the folder".
// Returns false (and prints why) on any error. Free with freeFrames().
bool loadFrames(const std::string& folder, FrameSet& out, int maxFrames = 0);

// Saves a width x height grayscale image (one byte per pixel, row by row)
// as a PNG. PNG is lossless, so saved outputs can be compared pixel by pixel.
// Creates the folder if it doesn't exist.
bool saveImage(const unsigned char* img, int width, int height, const std::string& path);

// Saves the standard outputs of a run into 'outputFolder':
//   background.png              (background rounded to 0-255)
//   mask_0001.png ... mask_M.png (one mask per frame, 0 or 255)
// 'masks' uses the pixel-major layout above.
// If outputFolder is "none", nothing is saved (fast benchmark runs).
bool saveResults(const std::string& outputFolder, const FrameSet& fs,
                 const float* background, const unsigned char* masks);

// ----------------------------------------------------------------------------
//    Helpers (implemented in common.cpp)
// ----------------------------------------------------------------------------

// Frees the memory allocated by loadFrames() and resets the FrameSet.
void freeFrames(FrameSet& fs);

// Copies frame f out of a pixel-major array into a normal image
// (out[p] = pixelMajor[p * numFrames + f]). 'out' must hold numPixels bytes.
// Works for both the frames and the masks.
void extractFrame(const unsigned char* pixelMajor, int numPixels, int numFrames,
                  int f, unsigned char* out);

// True if the output folder is "none" (any case): saving is switched off.
bool isNoSave(const std::string& outputFolder);

// "C:\a\b\large_50\" -> "large_50"
std::string folderName(const std::string& path);

// joinPath("out", "mask_0001.png") -> "out\mask_0001.png"
std::string joinPath(const std::string& folder, const std::string& file);

// numberedName("mask_", 1, ".png") -> "mask_0001.png"
std::string numberedName(const std::string& prefix, int index, const std::string& ext);

// ----------------------------------------------------------------------------
// 3. Program arguments
// ----------------------------------------------------------------------------
//  Usage:
//    program.exe <inputFolder> <TH> <threads> [outputFolder] [repeats]
//
//    inputFolder   folder of frames, e.g. ..\Data\Input\large_50
//    TH            threshold 0-255 (a pixel is foreground if |B - frame| > TH)
//    threads       OpenMP thread count (ignored by Sequential; MPI uses mpiexec -n)
//    outputFolder  optional, default ..\Data\OutPut\<dataset>_<version>
//                  use "none" to skip saving (for timing-only benchmark runs)
//    repeats       optional, run the timed part N times and report avg/best
//
//  With NO arguments (e.g. pressing F5) the defaults below are used.
// ----------------------------------------------------------------------------
struct Config
{
    std::string inputFolder  = "..\\Data\\Input\\small_10";
    int         threshold    = 30;
    int         numWorkers   = 4;
    std::string outputFolder = "";   // filled by parseArgs if not given
    int         repeats      = 1;
    std::string version      = "";   // "seq", "omp", "mpi", ... (set by parseArgs)
};

// Fills cfg from the command line. 'version' tags the default output folder
// and the RESULT line. Returns false if the arguments are invalid or -h was
// given (usage is printed); the program should then exit.
// quiet = true prints nothing (used by MPI ranks other than 0).
bool parseArgs(int argc, char** argv, Config& cfg, const std::string& version,
               bool quiet = false);

// Prints the configuration in a readable block.
void printConfig(const Config& cfg);

// ----------------------------------------------------------------------------
// 4. Timer
// ----------------------------------------------------------------------------
//  Wall-clock timer (std::chrono::steady_clock), millisecond results.
//  Use the SAME timer in all 3 versions so comparisons are fair.
//  NOT thread-safe to share one Timer between threads; time from one thread.
//
//      Timer t;
//      t.start();
//      ... only the computation (NOT loading / saving) ...
//      double ms = t.stopMs();
// ----------------------------------------------------------------------------
class Timer
{
public:
    void   start();
    double stopMs();          // ms since start()
private:
    long long startNs = 0;
};

// Prints ONE machine-readable line for the benchmark script (Hossam):
//   RESULT,<version>,<dataset>,<width>,<height>,<frames>,<workers>,<TH>,<avg_ms>,<best_ms>
void printResultLine(const Config& cfg, const FrameSet& fs, int workers,
                     double avgMs, double bestMs);
