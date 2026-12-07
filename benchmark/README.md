# Hossam: Testing and Benchmarking (Guide)

**Your task:** a script that runs all 3 versions on different sizes and thread/process counts, a **pixel-by-pixel check** of each parallel output against the sequential output, **timing tables and speedup charts**, plus the performance comparison, conclusion and putting the final report together.

**Deadline:** 19/12

This `benchmark/` folder is yours: put your script(s) and results here.

---

## 1. Before you start

1. **Pull** the latest code: `git pull`

2. **Visual Studio 2022** must have:

   - **Desktop development with C++** (Workloads tab)

   - **C++/CLI support for v143 build tools (Latest)** (Individual components)

   - **.NET Framework 4.8 targeting pack** (Individual components)

3. **Install Microsoft MPI** (runtime `msmpisetup.exe` **and** SDK `msmpisdk.msi`), then restart Visual Studio. You need `mpiexec` to run the MPI version.

4. Build **HPC_ProjectTemplate** and run the self-test:

   ```
   cd HPC_ProjectTemplate
   ..\x64\Release\HPC_ProjectTemplate.exe --selftest
   ```

---

## 2. Build everything in Release

**All timing must use Release | x64.** Debug has no optimizations and would make every speedup wrong.

From the repo folder, in a **Developer PowerShell**:

```
msbuild HPC_ProjectTemplate.sln /p:Configuration=Release /p:Platform=x64 /v:minimal
```

The programs are then:

| Version | Program | Run from |
|---|---|---|
| Sequential | `..\x64\Release\BG_Sequential.exe` | `BG_Sequential\` |
| OpenMP | `..\x64\Release\BG_OpenMP.exe` | `BG_OpenMP\` |
| MPI | `mpiexec -n <P> ..\x64\Release\BG_MPI.exe` | `BG_MPI\` |

---

## 3. How to run each version

**Arguments (same for all):**

```
<inputFolder> <TH> <threads> [outputFolder] [repeats]
```

| Argument | For benchmarking |
|---|---|
| `inputFolder` | e.g. `..\Data\Input\large_50` |
| `TH` | The value **Mi** announces (same for every run) |
| `threads` | OpenMP thread count. Ignored by Sequential. MPI uses `mpiexec -n` instead |
| `outputFolder` | **`none`** for timing runs (no saving, much faster). A real folder for correctness runs |
| `repeats` | **3 or more** |

**Always run from the version's project folder** (e.g. `cd BG_OpenMP`, then `..\x64\Release\BG_OpenMP.exe ...`). All `..\Data` paths are relative to that folder. Running from elsewhere gives "Input folder not found".

**Examples:**

```
cd BG_Sequential
..\x64\Release\BG_Sequential.exe ..\Data\Input\large_50 30 1 none 5

cd ..\BG_OpenMP
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5

cd ..\BG_MPI
mpiexec -n 4 ..\x64\Release\BG_MPI.exe ..\Data\Input\large_50 30 4 none 5
```

---

## 4. The RESULT line (parse this)

Every run prints exactly **one** line starting with `RESULT,`:

```
RESULT,<version>,<dataset>,<width>,<height>,<frames>,<workers>,<TH>,<avg_ms>,<best_ms>
```

| Field | Meaning |
|---|---|
| `version` | `seq`, `omp` or `mpi` |
| `dataset` | Folder name, e.g. `large_50` |
| `workers` | 1 for seq, threads for omp, processes for mpi |
| `avg_ms`, `best_ms` | Average and fastest of the timed runs |

**Use `best_ms`** for tables and charts: it's the most stable.

**What's timed:** only the algorithm (mean + masks, plus communication for MPI). Loading and saving aren't timed. Every version does **one untimed warm-up run** first, so all three are measured the same way.

---

## 5. Suggested test matrix

| | Values |
|---|---|
| **Datasets** | `small_*`, `medium_*`, `large_*`, `xlarge_*` (10 / 50 / 100 frames) and `odd_*` |
| **OpenMP threads** | 1, 2, 4, 8 (up to your CPU's core count) |
| **MPI processes** | 1, 2, 4, 8 (don't exceed your core count) |
| **Repeats** | 3–5 |

**Speedup** = `best_ms(seq) / best_ms(parallel)` for the same dataset.

**Efficiency** = speedup / workers.

Ask **Omar** which OpenMP schedule to use. If he uses `schedule(runtime)`, set it with `$env:OMP_SCHEDULE`, and **clear it** (`Remove-Item Env:OMP_SCHEDULE`) before other runs.

---

## 6. Pixel-by-pixel correctness check

1. Run each version **with a real output folder** (not `none`), using a **fresh, empty folder per run**, for example `..\Data\OutPut\check_large_50_omp8`. Saving doesn't delete old files, so a reused folder could hold leftover masks from a bigger dataset.

2. Each folder contains `background.png` and `mask_0001.png` … `mask_M.png`.

3. Compare **every file** against the sequential run (or Mi's references in `Data\Reference\`):

   - The **same set of file names** (same number of masks)

   - **Every pixel equal**

4. Outputs are **PNG (lossless)**, and all versions write them with the same code, so **identical results give byte-identical files**. A file hash or byte comparison works. If anything differs, a pixel comparison tells you **where**, which helps the teammate debug.

**Good datasets for checking:** `small_10`, `odd_50` (uneven sizes, catches MPI split bugs), `large_50`, with several thread/process counts each.

---

## 7. Pitfalls

- **Debug vs Release:** check that every exe path contains `Release`.

- **Working folder:** always `cd` into the version's folder before running it.

- **Leftover `OMP_SCHEDULE`** silently changes OpenMP **timings**. Clear it. (It must never change the *outputs*; if it does, that's a bug to report to Omar.)

- **Other apps running** (browser, games, updates) make timings noisy. Close them, and keep a laptop **plugged in**.

- **Small datasets may show no speedup** (thread and process start-up costs). That's a real finding for the report, not an error.

- **MPI is often slower than OpenMP** on one machine (sending ~200 MB of frames between processes). Also a valid finding.

- The `test` version in `HPC_ProjectTemplate` is only a toolbox demo. **Don't include its times.**

---

## 8. Optional: quality score

`Data\Input\native_50` has original-size frames, and **`native_50_groundtruth`** has CDnet's hand-made masks (`gt_0001.png` matches `frame_0001.jpg`). Values: **255** = moving, **0** = background, **50** = shadow, **85 / 170** = ignore. Comparing a run on `native_50` against these gives precision / recall / F-measure, a nice "quality" result for the report. Coordinate with **Mi**, who may use it for threshold tuning.

---

## 9. Checklist

- [ ] MS-MPI installed; everything builds in **Release | x64**

- [ ] Script runs all versions × datasets × worker counts and collects the `RESULT` lines

- [ ] Pixel-by-pixel check of omp and mpi against seq (fresh folders, several worker counts)

- [ ] Timing tables (`best_ms`) and speedup / efficiency charts

- [ ] Report: performance comparison, conclusion, final report assembly

---

## 10. Notes for AI assistants

- Write scripts in `benchmark/`. Don't edit `common/`, the `BG_*` projects or the `.vcxproj` files.

- Parse only lines starting with `RESULT,`.

- Run each exe from its own project folder and only use `x64\Release` builds.

- Don't commit or push. **The student pushes their own work** (course rule).
