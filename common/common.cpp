// ============================================================================
//  common.cpp  -  Arguments, timer and small helpers (plain native C++)
//  Owner: Mt
//  Compiled WITHOUT /clr (see the project file), so it runs as fast native code.
// ============================================================================
#include "common.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <cstring>
#include <cctype>
#include <iostream>
#include <sstream>

// ----------------------------------------------------------------------------
// Helpers
// ----------------------------------------------------------------------------
void freeFrames(FrameSet& fs)
{
    delete[] fs.data;
    fs = FrameSet();
}

void extractFrame(const unsigned char* pixelMajor, int numPixels, int numFrames,
                  int f, unsigned char* out)
{
    for (int p = 0; p < numPixels; p++)
        out[p] = pixelMajor[(size_t)p * numFrames + f];
}

bool isNoSave(const std::string& outputFolder)
{
    if (outputFolder.size() != 4) return false;
    std::string s = outputFolder;
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s == "none";
}

std::string folderName(const std::string& path)
{
    std::string s = path;
    while (!s.empty() && (s.back() == '\\' || s.back() == '/'))
        s.pop_back();
    size_t pos = s.find_last_of("\\/");
    return (pos == std::string::npos) ? s : s.substr(pos + 1);
}

std::string joinPath(const std::string& folder, const std::string& file)
{
    if (folder.empty()) return file;
    char last = folder.back();
    if (last == '\\' || last == '/') return folder + file;
    return folder + "\\" + file;
}

std::string numberedName(const std::string& prefix, int index, const std::string& ext)
{
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d", index);
    return prefix + buf + ext;
}

// ----------------------------------------------------------------------------
// Arguments
// ----------------------------------------------------------------------------
static void printUsage(const char* exe, std::ostream& out)
{
    out
        << "\nUsage:\n"
        << "  " << exe << " <inputFolder> <TH> <threads> [outputFolder] [repeats]\n\n"
        << "  inputFolder   folder of frames, e.g. ..\\Data\\Input\\large_50\n"
        << "  TH            threshold 0-255\n"
        << "  threads       OpenMP threads (ignored by Sequential; MPI uses mpiexec -n)\n"
        << "  outputFolder  optional, default ..\\Data\\OutPut\\<dataset>_<version>\n"
        << "                use \"none\" to skip saving (timing-only runs)\n"
        << "  repeats       optional, number of timed runs (default 1)\n\n"
        << "Example:\n"
        << "  " << exe << " ..\\Data\\Input\\large_50 30 8\n"
        << "  " << exe << " ..\\Data\\Input\\large_50 30 8 none 5   (benchmark: no saving, 5 runs)\n\n";
}

// Parses a whole string as an int in [minV, maxV]. Returns false otherwise.
static bool parseInt(const char* text, int minV, int maxV, int& out)
{
    if (text == nullptr || *text == '\0') return false;
    char* end = nullptr;
    long v = std::strtol(text, &end, 10);
    if (*end != '\0' || v < minV || v > maxV) return false;
    out = (int)v;
    return true;
}

bool parseArgs(int argc, char** argv, Config& cfg, const std::string& version, bool quiet)
{
    // In quiet mode, send all messages to a stream that is never printed
    std::ostringstream sink;
    std::ostream& out = quiet ? static_cast<std::ostream&>(sink) : std::cout;
    std::ostream& err = quiet ? static_cast<std::ostream&>(sink) : std::cerr;

    cfg = Config();
    cfg.version = version;
    const char* exe = (argc > 0 && argv[0]) ? argv[0] : "program.exe";

    if (argc >= 2 && (std::strcmp(argv[1], "-h") == 0 ||
                      std::strcmp(argv[1], "--help") == 0 ||
                      std::strcmp(argv[1], "/?") == 0))
    {
        printUsage(exe, out);
        return false;
    }

    if (argc == 1)
    {
        out << "[INFO] No arguments given, using defaults "
                     "(run with -h to see the options).\n";
    }

    if (argc >= 2) cfg.inputFolder = argv[1];

    if (argc >= 3 && !parseInt(argv[2], 0, 255, cfg.threshold))
    {
        err << "[ERROR] TH must be a whole number from 0 to 255, got '" << argv[2] << "'\n";
        printUsage(exe, out);
        return false;
    }

    if (argc >= 4 && !parseInt(argv[3], 1, 1024, cfg.numWorkers))
    {
        err << "[ERROR] threads must be a whole number from 1 to 1024, got '" << argv[3] << "'\n";
        printUsage(exe, out);
        return false;
    }

    if (argc >= 5) cfg.outputFolder = argv[4];

    if (argc >= 6 && !parseInt(argv[5], 1, 1000, cfg.repeats))
    {
        err << "[ERROR] repeats must be a whole number from 1 to 1000, got '" << argv[5] << "'\n";
        printUsage(exe, out);
        return false;
    }

    if (argc > 6)
        out << "[WARN] Extra arguments after the 5th were ignored.\n";

    if (cfg.outputFolder.empty())
        cfg.outputFolder = "..\\Data\\OutPut\\" + folderName(cfg.inputFolder) + "_" + version;

    return true;
}

void printConfig(const Config& cfg)
{
    std::cout << "----------------------------------------\n"
              << " Version : " << cfg.version << "\n"
              << " Input   : " << cfg.inputFolder << "\n"
              << " TH      : " << cfg.threshold << "\n"
              << " Workers : " << (cfg.version == "seq" ? std::string("1 (sequential)")
                                                    : std::to_string(cfg.numWorkers)) << "\n"
              << " Repeats : " << cfg.repeats << "\n"
              << " Output  : " << cfg.outputFolder << "\n"
              << "----------------------------------------\n";
}

// ----------------------------------------------------------------------------
// Timer
// ----------------------------------------------------------------------------
static long long nowNs()
{
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}

void Timer::start()
{
    startNs = nowNs();
}

double Timer::stopMs()
{
    return (nowNs() - startNs) / 1.0e6;
}

void printResultLine(const Config& cfg, const FrameSet& fs, int workers,
                     double avgMs, double bestMs)
{
    std::printf("RESULT,%s,%s,%d,%d,%d,%d,%d,%.3f,%.3f\n",
                cfg.version.c_str(), folderName(cfg.inputFolder).c_str(),
                fs.width, fs.height, fs.numFrames, workers, cfg.threshold,
                avgMs, bestMs);
    std::fflush(stdout);
}
