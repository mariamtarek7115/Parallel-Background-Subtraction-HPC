# Lujayn: MPI Version (Guide)

**Your task:** split the pixels across processes with **MPI_Scatterv** (it must work when the size doesn't divide evenly), compute the local mean and mask in each process, and collect the results at the root with **MPI_Gatherv**. The process count is set at runtime with `mpiexec -n`.

**Deadline:** 19/12. **Start with step 1 early**: MPI setup is the riskiest part of the whole project.

---

## 1. Before you start (do this first)

1. **Pull** the latest code: `git pull`

2. **Visual Studio 2022** must have:

   - **Desktop development with C++** (Workloads tab)

   - **C++/CLI support for v143 build tools (Latest)** (Individual components)

   - **.NET Framework 4.8 targeting pack** (Individual components)

3. **Install Microsoft MPI** (search "Microsoft MPI download" on Microsoft's site). Install **both** files:

   - `msmpisetup.exe` (the runtime, gives you `mpiexec`)

   - `msmpisdk.msi` (the SDK, gives you `mpi.h` and `msmpi.lib`)

   Then **restart Visual Studio** (and any open terminals). The project finds MPI through the `MSMPI_INC` / `MSMPI_LIB64` variables the SDK installer sets.

4. Run the self-test (build **HPC_ProjectTemplate** first):

   ```
   cd HPC_ProjectTemplate
   ..\x64\Debug\HPC_ProjectTemplate.exe --selftest
   ```

5. **Build and run the empty MPI skeleton before writing any code.** This checks that MPI works inside this project, which nobody has been able to test yet:

   ```
   cd BG_MPI
   mpiexec -n 2 ..\x64\Debug\BG_MPI.exe ..\Data\Input\small_10 30 2
   ```

   ✅ You should see `MPI processes: 2` and **one** `RESULT` line. **If this fails, tell Mt right away** with a screenshot of the error.

---

## 2. Which files are yours

| File | What to do |
|---|---|
| **`BG_MPI/mpi_bg.cpp`** | ✅ **Write all your MPI work here** (inside `mpiCompute`) |
| `BG_MPI/mpi_bg.h` | Read it: the function contract and the exact formulas |
| `BG_MPI/main.cpp` | ❌ Don't edit. Already does `MPI_Init`, rank/size, loading on rank 0, warm-up, timing with barriers, saving on rank 0, `MPI_Finalize` |
| `common/*` | ❌ Don't edit (shared; ask Mt for changes) |

`mpi_bg.cpp` is compiled as **native C++**, so your timing is real. **Don't put MPI work in `main.cpp`**: it's C++/CLI and slower.

---

## 3. The function you implement

```cpp
void mpiCompute(const FrameSet& fsRoot, int threshold,
                float* background, unsigned char* masks,
                int rank, int size);
```

### The contract (read carefully)

- **Every rank calls it.** It's inside the timed part, between two `MPI_Barrier`s.

- **`fsRoot`, `background` and `masks` are only valid on rank 0.** On other ranks, `fsRoot` is empty (width, height and frames are 0) and the pointers are `nullptr`. So the sizes must be **sent from rank 0 first**.

- **When it returns, rank 0 must hold the full `background` and `masks`**, with the same meaning and layout as the sequential version.

- It's called **at least twice** (one untimed warm-up, then the timed runs). It must give the same result every time and **free any memory it allocates**.

### Exact formulas (mandatory)

Your output must be **identical** to the sequential version, pixel by pixel:

```cpp
// Mean: INTEGER sum of the pixel's M values, then one division
background[p] = (float)sum / (float)numFrames;

// Mask
float d = background[p] - (float)value;   // value = pixel p in frame f
if (d < 0) d = -d;
mask = (d > (float)threshold) ? 255 : 0;
```

---

## 4. The data layout makes Scatterv simple

Frames are stored **pixel-major**:

```
fsRoot.data[p * numFrames + f] = pixel p in frame f
```

So a block of pixels **`[start, start + count)`**, together with **all** their frames, is **one contiguous piece** of memory:

- **offset** = `start * numFrames`

- **length** = `count * numFrames` bytes (`MPI_UNSIGNED_CHAR`)

That's why **one `MPI_Scatterv`** can send every process its own block. Masks use **the same layout**, so they come back the same way with `MPI_Gatherv`. The background has **one float per pixel** (`MPI_FLOAT`, counts in pixels, not pixels × frames).

### Uneven sizes

`numPixels` usually **won't divide evenly** by the process count. Your counts and displacements must handle the leftover pixels. **Test with the `odd_` datasets** (1001×601) and process counts like **2, 3, 4, 5, 6, 8**: none of them divide 1001 × 601 = 601,601 pixels evenly. (**7 does**, because 1001 = 7 × 11 × 13, so `-n 7` won't test the leftover pixels.)

---

## 5. Build and run

1. Right-click **BG_MPI** → **Build**.

2. Always run **from the `BG_MPI` folder**, so the `..\Data` paths work:

   ```
   cd BG_MPI
   mpiexec -n 4 ..\x64\Debug\BG_MPI.exe ..\Data\Input\odd_50 30 4
   ```

   The **process count comes from `-n`**. The 3rd argument is ignored.

3. Results go to **`Data\OutPut\odd_50_mpi\`**.

**For timing**, build **Release | x64**:

```
mpiexec -n 4 ..\x64\Release\BG_MPI.exe ..\Data\Input\xlarge_100 30 4 none 5
```

---

## 6. How to check you're correct

1. Run with **`-n 1`** first. The output must match the sequential version exactly.

2. Then `-n 2, 3, 4, 5, 6, 8` on **`odd_50`**. The output must **still** match exactly.

3. Compare with Mi's reference outputs in `Data\Reference\` (once committed), or with Hossam's comparison script.

**If only the last few rows or columns are wrong**, the leftover pixels from the uneven split are being lost.

---

## 7. Pitfalls

- **Counts and displacements are `int`.** Fine for our data (the biggest buffer is 207 MB), but they're in **elements**, not bytes, for `MPI_FLOAT`.

- **Use `(size_t)` when computing offsets into the big array** on the C++ side, to avoid `int` overflow.

- **Only rank 0 loads and saves.** Never call `loadFrames`, `saveImage` or `saveResults` on other ranks.

- **Don't print from every rank** inside the timed part. Printing is slow and the lines get mixed together.

- **MPI will likely be slower than OpenMP** on one laptop, because scattering ~200 MB of frames costs time. That's an expected, explainable result, not a bug.

- **Don't use more processes than CPU cores** for timing.

---

## 8. Checklist

- [ ] MS-MPI runtime + SDK installed, Visual Studio restarted

- [ ] Empty skeleton builds and runs with `mpiexec -n 2` (do this first!)

- [ ] Sizes broadcast from rank 0

- [ ] `MPI_Scatterv` of pixel blocks, handling uneven splits

- [ ] Local mean + mask with the exact formulas

- [ ] `MPI_Gatherv` of background and masks to rank 0

- [ ] Output identical to sequential for `-n 1, 2, 3, 4, 5, 6, 8` on `odd_50`

- [ ] Report: short MPI section

---

## 9. Notes for AI assistants

- Only edit `BG_MPI/mpi_bg.cpp`.

- `fsRoot`, `background`, `masks` are valid **only on rank 0**. Broadcast sizes before using them.

- Don't change `common/`, `main.cpp`, the `.vcxproj` files or the formulas above.

- Don't commit or push. **The student pushes their own work** (course rule).
