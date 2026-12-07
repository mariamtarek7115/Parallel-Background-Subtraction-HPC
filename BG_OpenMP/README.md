# Omar: OpenMP Version (Guide)

**Your task:** parallelize the mean and mask loops with OpenMP, set the thread count at runtime, and compare **static vs dynamic** scheduling.

**Deadline:** 19/12

---

## 1. Before you start

1. **Pull** the latest code: `git pull`

2. **Visual Studio 2022** must have:

   - **Desktop development with C++** (Workloads tab)

   - **C++/CLI support for v143 build tools (Latest)** (Individual components)

   - **.NET Framework 4.8 targeting pack** (Individual components)

3. Open **`HPC_ProjectTemplate.sln`**, choose **x64**, build **HPC_ProjectTemplate**, and run the self-test:

   ```
   cd HPC_ProjectTemplate
   ..\x64\Debug\HPC_ProjectTemplate.exe --selftest
   ```

   It must end with **ALL TESTS PASSED**.

4. Skim **`FOUNDATION_README.md`** in the repo root, especially sections 4, 5 and 7b.

---

## 2. Which files are yours

| File | What to do |
|---|---|
| **`BG_OpenMP/openmp_bg.cpp`** | ✅ **Write your OpenMP code here.** It's the only file you need to edit |
| `BG_OpenMP/openmp_bg.h` | Read it: function signatures and the exact formulas |
| `BG_OpenMP/main.cpp` | ❌ Don't edit. Already wired: arguments → `setThreadCount()` → load → warm-up → timed algorithm → save |
| `common/*` | ❌ Don't edit (shared; ask Mt for changes) |

`openmp_bg.cpp` is compiled as **native C++ with `/openmp`** (already set in the project). **Never put algorithm code in `main.cpp`**: it's C++/CLI and slower, and OpenMP there isn't set up.

---

## 3. What you must implement

```cpp
void setThreadCount(int threads);     // already done: calls omp_set_num_threads
void computeBackground(const FrameSet& fs, float* background);
void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks);
```

The thread count comes from the **3rd argument** (`<threads>`), so it's set at runtime. Nothing to add for that.

### Exact formulas (mandatory)

Your output must be **identical** to Mi's sequential version, pixel by pixel:

```cpp
// Mean: INTEGER sum of the pixel's M values, then one division
background[p] = (float)sum / (float)fs.numFrames;

// Mask
float d = background[p] - (float)fs.at(p, f);
if (d < 0) d = -d;
masks[(size_t)p * fs.numFrames + f] = (d > (float)threshold) ? 255 : 0;
```

The **integer** sum is what makes results identical no matter how threads split the work. Don't switch it to a float sum.

---

## 4. Data you get

| Name | Meaning |
|---|---|
| `fs.at(p, f)` | Gray value of pixel `p` in frame `f` |
| `fs.numPixels()`, `fs.numFrames` | Sizes (both `int`) |
| `background[p]` | You fill this (float) |
| `masks[(size_t)p * fs.numFrames + f]` | You fill this (0 or 255) |

**Layout:** pixel-major, so each pixel's M values sit next to each other in memory. **Always index with `(size_t)p * fs.numFrames + f`.**

---

## 5. OpenMP rules in Visual Studio (important)

Visual Studio supports only **OpenMP 2.0**:

- The loop counter of `#pragma omp parallel for` must be a **signed `int`**. `size_t` gives error **C3016**.

- **No `collapse`**, no `simd`, no tasks.

- `schedule(static)`, `schedule(dynamic, chunk)` and `schedule(runtime)` all work.

### Static vs dynamic without rebuilding

Use `schedule(runtime)` in your pragmas, then choose the schedule before each run:

```
$env:OMP_SCHEDULE = "static"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5

$env:OMP_SCHEDULE = "dynamic,1024"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5
```

**Clear it afterwards** (`Remove-Item Env:OMP_SCHEDULE`), or it silently affects later runs in that terminal. Tell Hossam which schedule his benchmarks should use.

---

## 6. Build and run

1. Right-click **BG_OpenMP** → **Set as Startup Project**, then **Build**.

2. Run from **your project folder**:

   ```
   cd BG_OpenMP
   ..\x64\Debug\BG_OpenMP.exe ..\Data\Input\small_10 30 4
   ```

3. Results go to **`Data\OutPut\small_10_omp\`**.

**For timing**, build **Release | x64** and use `none` (no saving) with `repeats`:

```
..\x64\Release\BG_OpenMP.exe ..\Data\Input\xlarge_100 30 8 none 5
```

Look at **`best_ms`** in the `RESULT` line.

---

## 7. How to check you're correct

1. Run with **1 thread** first. The output must match the sequential version exactly.

2. Then 2, 4, 8 threads. The output must **still** match exactly.

3. Compare against Mi's reference outputs in `Data\Reference\` (once she commits them), or ask Hossam's comparison script.

**If outputs change with the thread count, you have a race condition** (threads writing to a shared variable).

---

## 8. Pitfalls

- **Race conditions:** variables like the running sum must be **private to each thread** (declared inside the loop, or listed as private).

- **Don't call `loadFrames`, `saveImage` or `saveResults` inside a parallel region.** They're not thread-safe (they're only in `main.cpp` anyway).

- **Small datasets may not speed up**, or may even slow down, because starting threads has a cost. That's a valid result to explain in the report, not a bug.

- **Debug builds are slow.** Only use **Release** numbers.

- The functions run **several times** per program (warm-up plus timed runs). They must not leak memory.

---

## 9. Checklist

- [ ] Self-test passes on your PC

- [ ] Mean and mask loops parallelized, exact formulas used

- [ ] Output identical to sequential for 1, 2, 4, 8 threads

- [ ] Static vs dynamic compared (Release, `none`, repeats ≥ 3, `best_ms`)

- [ ] Told Hossam which schedule to benchmark

- [ ] Report: OpenMP implementation section (what you parallelized, scheduling comparison)

---

## 10. Notes for AI assistants

- Only edit `BG_OpenMP/openmp_bg.cpp`.

- Remember: **OpenMP 2.0 only** (signed `int` loop counters, no `collapse`).

- Don't change `common/`, `main.cpp`, the `.vcxproj` files or the formulas above.

- Don't commit or push. **The student pushes their own work** (course rule).
