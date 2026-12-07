# Foundation: How to Use the Shared Code

Shared toolbox for all 3 versions. **Owner: Mt.**

---

## Personal guides: start here

Each teammate has a guide in their own folder with **everything they need**: which file to edit, the exact formulas, how to build, run and check, pitfalls and a checklist.

| Who | Guide |
|---|---|
| **Mi**: Sequential | `BG_Sequential/README.md` |
| **Omar**: OpenMP | `BG_OpenMP/README.md` |
| **Lujayn**: MPI | `BG_MPI/README.md` |
| **Hossam**: Testing & benchmarking | `benchmark/README.md` |

This file is the shared reference behind those guides.

---

## 0. One-time setup (everyone)

Install **Visual Studio 2022** (Community is free). In the **Visual Studio Installer**, make sure you have:

- **Workloads** tab: **Desktop development with C++**

- **Individual components** tab: **C++/CLI support for v143 build tools (Latest)** and **.NET Framework 4.8 targeting pack**

**Lujayn and Hossam also need Microsoft MPI**: install the runtime (`msmpisetup.exe`) and the SDK (`msmpisdk.msi`), then restart Visual Studio.

Then `git pull`, open **`HPC_ProjectTemplate.sln`**, choose **x64**, and run the self-test (section 9) to check your setup.

---

## 1. Project layout

```
HPC-project/
├── HPC_ProjectTemplate.sln     open this one
├── common/                     shared code (Mt), don't edit without telling Mt
│   ├── common.h                everything you can use: read this first
│   ├── common.cpp              arguments, timer, helpers
│   └── image_io.cpp            loading/saving images (the only C++/CLI file)
├── HPC_ProjectTemplate/        foundation test program (Mt)
├── BG_Sequential/              Mi:     edit sequential.cpp   (guide: README.md)
├── BG_OpenMP/                  Omar:   edit openmp_bg.cpp    (guide: README.md)
├── BG_MPI/                     Lujayn: edit mpi_bg.cpp       (guide: README.md)
├── benchmark/                  Hossam: scripts + results     (guide: README.md)
├── Data/Input/                 dataset (17 folders, don't modify)
├── Data/OutPut/                results are written here (not pushed to Git)
└── scripts/make_datasets.ps1   how the dataset was made
```

**Each person only edits their own algorithm file.** `main.cpp` in each project is already wired up: arguments → load → timed algorithm → save → RESULT line.

---

## 2. Running your project

1. In **Solution Explorer**, right-click your project → **Set as Startup Project**.

2. Use **x64** in the toolbar.

3. Press **Ctrl + F5**. With no arguments it uses `..\Data\Input\small_10`, TH = 30, 4 threads.

**To pass arguments:** right-click the project → **Properties** → **Debugging** → **Command Arguments**, for example:

```
..\Data\Input\large_50 30 8
```

### Running from a terminal: one rule

**Always run from your project folder** (e.g. `BG_OpenMP\`) and call the exe through `..\x64\...`. All default paths (`..\Data\...`) are relative to the project folder, which is also what Visual Studio uses.

```
cd BG_OpenMP
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8
```

Running from inside `x64\Release\` gives "Input folder not found". The error message prints the current folder to help.

---

## 3. Arguments

```
program.exe <inputFolder> <TH> <threads> [outputFolder] [repeats]
```

| Argument | Meaning |
|---|---|
| `inputFolder` | Folder of frames, e.g. `..\Data\Input\large_50` |
| `TH` | Threshold 0–255 |
| `threads` | OpenMP threads (ignored by Sequential; MPI uses `mpiexec -n`) |
| `outputFolder` | Optional. Default `..\Data\OutPut\<dataset>_<version>`. Use **`none`** to skip saving |
| `repeats` | Optional. Timed runs; prints average and best |

---

## 4. Data layout (important)

All frames are in **one array**, **pixel by pixel**:

```
fs.data[p * fs.numFrames + f]  =  gray value of pixel p in frame f
p = row * width + col
```

- Use `fs.at(p, f)` to read a value.

- `fs.numPixels()`, `fs.numFrames`, `fs.width`, `fs.height` give the sizes.

- **Masks use the same layout:** `masks[(size_t)p * fs.numFrames + f]` = 0 or 255.

- **Always index with `(size_t)p * fs.numFrames + f`** (as `fs.at()` does). A plain `int` multiplication can overflow on big datasets.

- **Background:** `background[p]` (float).

**For MPI:** pixels `[start, start + count)` with all their frames are **one contiguous block**: offset `start * numFrames`, length `count * numFrames` bytes. One `MPI_Scatterv` is enough. MPI counts are `int`, so one buffer must stay below 2³¹ bytes (about 1000 frames at 1920×1080; the biggest dataset is 207 MB).

---

## 5. Rule for identical results

Hossam compares outputs **pixel by pixel**, so all 3 versions must use **exactly these formulas** (they're also in each project's header):

```cpp
// Mean: integer sum of the pixel's M values, then one division
background[p] = (float)sum / (float)fs.numFrames;

// Mask: float difference, then compare with TH
float d = background[p] - (float)fs.at(p, f);
if (d < 0) d = -d;
masks[(size_t)p * fs.numFrames + f] = (d > (float)threshold) ? 255 : 0;
```

Small differences like `abs((int)background[p] - v)` (which cuts off the decimals) give **different masks**, even though they look correct.

Outputs are saved as **PNG** (lossless), so equal results give byte-identical images.

---

## 6. Output

Each run writes into its output folder:

- `background.png`

- `mask_0001.png` … `mask_M.png`

It also prints one line for the benchmark script:

```
RESULT,<version>,<dataset>,<width>,<height>,<frames>,<workers>,<TH>,<avg_ms>,<best_ms>
```

**Note:** saving doesn't delete old files. If you reuse a custom output folder with a dataset that has fewer frames, older `mask_XXXX.png` files stay behind. The default folders include the dataset name, so this only happens with custom folders. Use a fresh folder per run when comparing outputs.

---

## 7. Timing rules

- **Benchmark in Release x64, never Debug.** Debug has no optimizations and can be several times slower, which makes speedups wrong. Build with the toolbar set to **Release | x64**; the exe is then in `..\x64\Release\` (seen from your project folder).

- Only the **algorithm** is timed, not loading or saving. This is already done in `main.cpp`.

- All versions use the same `Timer` (wall clock, milliseconds).

- Every version does **one untimed warm-up run** before timing (memory, caches, OpenMP thread pool), so the first timed run isn't penalised.

- Use `repeats` ≥ 3 and report **`best_ms`** for the most stable numbers.

- For timing-only runs, pass **`none`** as the output folder so the masks aren't saved (much faster):

```
cd BG_OpenMP
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5
```

---

## 7b. OpenMP notes (Omar)

- Visual Studio supports **OpenMP 2.0**: `parallel for` loop counters must be signed `int`, and there's no `collapse`.

- **Static vs dynamic without rebuilding:** use `schedule(runtime)` and set the schedule before running:

```
$env:OMP_SCHEDULE = "static"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5
$env:OMP_SCHEDULE = "dynamic,1024"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5
```

- **Never call `loadFrames`, `saveImage` or `saveResults` inside a parallel region** (or on MPI ranks other than 0). They're not thread-safe.

---

## 8. MPI (Lujayn)

Needs **Microsoft MPI**: install both the runtime (`msmpisetup.exe`) and the SDK (`msmpisdk.msi`), then restart Visual Studio. Run from the `BG_MPI` folder:

```
cd BG_MPI
mpiexec -n 4 ..\x64\Release\BG_MPI.exe ..\Data\Input\odd_50 30 4
```

Use the **odd_** datasets (1001×601) to test sizes that don't divide evenly. Only rank 0 prints argument messages.

**Build and run the empty skeleton once before writing MPI code** (`mpiexec -n 2` on `small_10`), to confirm MS-MPI works with this project.

---

## 9. Self-test (checks your setup and the toolbox)

```
cd HPC_ProjectTemplate
..\x64\Release\HPC_ProjectTemplate.exe --selftest
```

(Use `x64\Debug` if you built Debug.) It runs 26 automatic checks (lossless save/load, every pixel identical after a round trip, pixel-major layout, error handling, saveResults rounding and file names, arguments) and ends with **ALL TESTS PASSED**. The exit code is 0 on success, 1 on failure.

---

## 10. Datasets

| Folders | Size | Frames | Use |
|---|---|---|---|
| `small_*`, `medium_*`, `large_*`, `xlarge_*` | 320×240 to 1920×1080 | 10 / 50 / 100 | Speed tests |
| `odd_*` | 1001×601 | 10 / 50 / 100 | Sizes that don't split evenly (MPI) |
| `native_50` | Original 360×240, not resized | 50 | Quality check against ground truth |
| `native_50_groundtruth` | Same | 50 masks | CDnet's hand-made masks for `native_50` |

All frames come from **CDnet 2014, baseline / pedestrians**. The bigger sizes are scaled-up copies, made by `scripts/make_datasets.ps1`.

**Ground truth** (`gt_0001.png` matches `frame_0001.jpg`): 0 = background, 255 = moving, 50 = shadow, 85 and 170 = ignore. See the README inside that folder. Anyone who wants to score masks (precision / recall / F-measure) can compare a run on `native_50` with these files.

**Don't load `native_50_groundtruth` as input**: it holds masks, not frames. Likewise, don't pass `..\Data\Input` itself as the input folder; always pick one dataset folder.

---

## 11. Why algorithm files are "native"

The image loader needs C++/CLI, which runs **slower** than normal C++. So only `image_io.cpp`, the `main.cpp` files and the test program's `Source.cpp` use C++/CLI. **Every algorithm file is compiled as normal C++**, so the timings are real. **Write your algorithm only in your algorithm file, never in `main.cpp`.**
