# Mi: Sequential Version (Guide)

**Your task:** the reference version of background subtraction. Every other version is checked against **your** output, so correctness matters more than speed here.

**Deadline:** 19/12

---

## 1. Before you start

1. **Pull** the latest code: `git pull`

2. **Visual Studio 2022** must have:

   - **Desktop development with C++** (Workloads tab)

   - **C++/CLI support for v143 build tools (Latest)** (Individual components)

   - **.NET Framework 4.8 targeting pack** (Individual components)

3. Open **`HPC_ProjectTemplate.sln`**, choose **x64**, and run the self-test to check your setup:

   ```
   cd HPC_ProjectTemplate
   ..\x64\Debug\HPC_ProjectTemplate.exe --selftest
   ```

   It must end with **ALL TESTS PASSED**. (Build `HPC_ProjectTemplate` first.)

4. Skim **`FOUNDATION_README.md`** in the repo root, especially sections 4 and 5.

---

## 2. Which files are yours

| File | What to do |
|---|---|
| **`BG_Sequential/sequential.cpp`** | ✅ **Write your algorithm here.** It's the only file you need to edit |
| `BG_Sequential/sequential.h` | Read it: it has the function signatures and the exact formulas |
| `BG_Sequential/main.cpp` | ❌ Don't edit. Already wired: arguments → load → warm-up → timed algorithm → save |
| `common/*` | ❌ Don't edit (shared by everyone; ask Mt for changes) |

`sequential.cpp` is compiled as **normal native C++**, so your timing is real. **Never put algorithm code in `main.cpp`**: that file is C++/CLI and runs slower.

---

## 3. What you must implement

Two functions in `sequential.cpp`:

```cpp
void computeBackground(const FrameSet& fs, float* background);
void computeMasks(const FrameSet& fs, const float* background, int threshold,
                  unsigned char* masks);
```

### Exact formulas (mandatory)

All 3 versions must use **exactly** these, so Hossam's pixel-by-pixel comparison passes:

```cpp
// Mean: INTEGER sum of the pixel's M values, then one division
background[p] = (float)sum / (float)fs.numFrames;

// Mask: float difference, absolute value, compare with TH
float d = background[p] - (float)fs.at(p, f);
if (d < 0) d = -d;
masks[(size_t)p * fs.numFrames + f] = (d > (float)threshold) ? 255 : 0;
```

**Don't** use `abs((int)background[p] - v)`, `round()`, `double`, or `>=`. Each one gives slightly different masks, and the comparison with the parallel versions would fail.

---

## 4. Data you get (already loaded for you)

| Name | Meaning |
|---|---|
| `fs.at(p, f)` | Gray value (0–255) of pixel `p` in frame `f` |
| `fs.numPixels()` | width × height |
| `fs.numFrames` | M |
| `fs.width`, `fs.height` | Image size |
| `background[p]` | **You fill this** (float, one per pixel) |
| `masks[(size_t)p * fs.numFrames + f]` | **You fill this** (0 or 255, one per pixel per frame) |

**Layout:** pixel-major, so all M values of pixel 0 come first, then pixel 1, and so on. Pixel index `p = row * width + col`.

**Always index with `(size_t)p * fs.numFrames + f`.** A plain `int` multiplication can overflow on big datasets.

---

## 5. Build and run

1. Right-click **BG_Sequential** → **Set as Startup Project**, then **Build**.

2. Run from **your project folder**:

   ```
   cd BG_Sequential
   ..\x64\Debug\BG_Sequential.exe ..\Data\Input\small_10 30 1
   ```

3. Results appear in **`Data\OutPut\small_10_seq\`**: `background.png` and `mask_0001.png` … `mask_0010.png`.

**Arguments:** `<inputFolder> <TH> <threads> [outputFolder] [repeats]`. The `threads` value is ignored by the sequential version.

---

## 6. Threshold tuning (your report section)

1. Run with different TH values, for example **10, 20, 30, 40, 60**, each into its own folder:

   ```
   ..\x64\Debug\BG_Sequential.exe ..\Data\Input\medium_50 20 1 ..\Data\OutPut\tune_TH20
   ```

2. Compare the masks visually. Too low a TH gives noise (speckles); too high loses parts of people.

3. **Optional, but strong for the report:** measure quality with **ground truth**.

   - Run on **`native_50`** (original-size frames).

   - Compare your masks with **`Data\Input\native_50_groundtruth\gt_XXXX.png`** (`gt_0001` matches `frame_0001`).

   - Ground-truth values: **255** = moving, **0** = background, **50** = shadow, **85 / 170** = ignore these pixels.

   - Compute precision, recall and F-measure for each TH and pick the best.

4. **Announce the final TH to the team.** Everyone uses the same value in their tests.

---

## 7. Reference outputs

Hossam compares the parallel versions against your output.

1. Agree with **Hossam** on the list of datasets (suggestion: `small_10`, `odd_50`, `large_50`, `native_50`).

2. Build in **Release | x64** and save each into a clean folder, for example:

   ```
   ..\x64\Release\BG_Sequential.exe ..\Data\Input\odd_50 <TH> 1 ..\Data\Reference\odd_50
   ```

3. Commit `Data/Reference/` (it isn't ignored by Git) and tell the team.

---

## 8. Pitfalls

- **Use a fresh output folder per run.** Saving doesn't delete old files, so leftover `mask_XXXX.png` files from a bigger dataset would stay.

- **Don't load `native_50_groundtruth` as input**, and don't pass `..\Data\Input` itself. Always pick one dataset folder.

- **Debug builds are slow.** Fine for checking results; use **Release** for any timing.

- The functions run **twice or more** per program (one untimed warm-up plus the timed runs). They must give the same result every time and must not allocate memory without freeing it.

---

## 9. Checklist

- [ ] Self-test passes on your PC

- [ ] `computeBackground` and `computeMasks` use the exact formulas

- [ ] Masks look right on `small_10` and `medium_50`

- [ ] TH chosen and announced to the team

- [ ] Reference outputs saved in Release and committed

- [ ] Report: algorithm explanation, threshold tuning, output screenshots

---

## 10. Notes for AI assistants

- Only edit `BG_Sequential/sequential.cpp`.

- Don't change `common/`, `main.cpp`, the `.vcxproj` files or the formulas above.

- Don't commit or push. **The student pushes their own work** (course rule).
