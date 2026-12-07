# Foundation: How to Use the Shared Code

Shared toolbox for all 3 versions. **Owner: Mt.**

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
├── BG_Sequential/              Mi:     edit sequential.cpp
├── BG_OpenMP/                  Omar:   edit openmp_bg.cpp
├── BG_MPI/                     Lujayn: edit mpi_bg.cpp
├── Data/Input/                 dataset v1 (15 folders, don't modify)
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
| `outputFolder` | Optional. Default `..\Data\OutPut\<dataset>_<version>` |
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

- **Masks use the same layout:** `masks[p * fs.numFrames + f]` = 0 or 255.

- **Background:** `background[p]` (float).

**For MPI:** pixels `[start, start + count)` with all their frames are **one contiguous block**: offset `start * numFrames`, length `count * numFrames` bytes. One `MPI_Scatterv` is enough.

---

## 5. Rule for identical results

Hossam compares outputs **pixel by pixel**, so all 3 versions must compute the mean **the same way**:

```cpp
int sum = 0;                       // integer sum of the pixel's M values
...
background[p] = (float)sum / (float)fs.numFrames;
```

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

---

## 7. Timing rules

- Only the **algorithm** is timed, not loading or saving. This is already done in `main.cpp`.

- All versions use the same `Timer` (wall clock, milliseconds).

- Use `repeats` (e.g. 5) for stable numbers.

---

## 8. MPI (Lujayn)

Needs **Microsoft MPI**: install both the runtime (`msmpisetup.exe`) and the SDK (`msmpisdk.msi`), then restart Visual Studio. Run from the `BG_MPI` folder:

```
cd BG_MPI
mpiexec -n 4 ..\x64\Debug\BG_MPI.exe ..\Data\Input\odd_50 30 4
```

Use the **odd_** datasets (1001×601) to test sizes that don't divide evenly.

---

## 9. Why algorithm files are "native"

The image loader needs C++/CLI, which runs **slower** than normal C++. So only `image_io.cpp` and the `main.cpp` files use C++/CLI. **Every algorithm file is compiled as normal C++**, so the timings are real. **Write your algorithm only in your algorithm file, never in `main.cpp`.**
