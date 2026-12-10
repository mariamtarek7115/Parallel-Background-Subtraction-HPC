# OpenMP Implementation – Team Handoff

**Project:** Parallel Background Subtraction  
**Module:** OpenMP Implementation  
**Responsible Developer:** Omar Ahmed Abouraia  
**Status:** Implementation, correctness verification, and initial benchmarking completed  
**Build Environment:** Visual Studio 2022 – x64  
**Date:** December 2026

---

## 1. Handoff Overview

This document summarizes the OpenMP implementation, correctness verification, performance benchmarking, and scheduling experiments completed for the Parallel Background Subtraction HPC project.

The handoff is intended to help the team:

- Integrate the OpenMP implementation with the Sequential and MPI implementations.
- Compare the performance of the three implementations.
- Reproduce the OpenMP experiments.
- Use the measurements in the final project report.

### Delivered components

| Component | Status |
|---|---|
| OpenMP background computation | Completed |
| OpenMP foreground-mask generation | Completed |
| Runtime thread-count support | Completed |
| Runtime scheduling support | Completed |
| Debug build | Successful |
| Release build | Successful |
| Correctness verification | Passed on tested configurations |
| Performance benchmarking | Completed on medium and large datasets |
| Scheduling/chunk-size experiments | Completed |
| Team handoff documentation | Prepared |

## 2. Problem Description

The project receives `M` grayscale frames of identical dimensions, captured by a static camera. It estimates a background image by averaging the intensity of each pixel across all frames, then generates one binary foreground mask per input frame.

### 2.1 Background estimation

For every pixel position `p`:

\[
B[p] = \frac{1}{M}\sum_{f=0}^{M-1} I_f[p]
\]

Where:

- `B[p]` is the estimated background intensity at pixel `p`.
- `I_f[p]` is the intensity of pixel `p` in frame `f`.
- `M` is the number of input frames.

### 2.2 Foreground-mask generation

For every frame and pixel:

\[
D_f[p] = |B[p] - I_f[p]|
\]

The binary mask is generated using the configured threshold `TH`:

\[
Mask_f[p] =
\begin{cases}
255 & \text{if } D_f[p] > TH\\
0 & \text{otherwise}
\end{cases}
\]

A value of `255` represents foreground, while `0` represents background. The algorithm performs pixel-level background subtraction; it does not recognize or classify objects.

## 3. OpenMP Implementation

### 3.1 Modified source file

The OpenMP implementation is contained in:

```text
BG_OpenMP/
└── openmp_bg.cpp
```

The implementation provides the existing project interfaces:

```cpp
void setThreadCount(int threads);

void computeBackground(const FrameSet& fs, float* background);

void computeMasks(
    const FrameSet& fs,
    const float* background,
    int threshold,
    unsigned char* masks
);
```

The existing project infrastructure handles command-line arguments, input loading, output saving, and execution timing.

### 3.2 Parallelization strategy

Both computational functions parallelize the outer pixel loop using:

```cpp
#pragma omp parallel for schedule(runtime)
```

The loop iterates over all pixel positions:

```cpp
for (int p = 0; p < fs.numPixels(); p++)
```

Each pixel iteration is independent, so different threads can process different pixel positions concurrently.

**Background computation:** each iteration initializes a local sum, accumulates the pixel's values across all frames, calculates the average, and writes `background[p]`.

**Mask computation:** each iteration reads `background[p]`, visits the corresponding pixel in every frame, calculates the absolute difference, compares it with the threshold, and writes the corresponding mask values.

The inner frame loop remains sequential. The outer pixel loop is parallelized.

### 3.3 Data layout

The project uses a pixel-major data layout. Input values are accessed through:

```cpp
fs.at(p, f)
```

The corresponding output mask index is:

```cpp
masks[(size_t)p * fs.numFrames + f]
```

This indexing must be preserved because it matches the existing `FrameSet` representation and Sequential implementation.

### 3.4 Thread management

The thread-count function uses:

```cpp
omp_set_num_threads(threads);
```

The number of OpenMP threads is therefore configurable through the existing command-line interface. Correctness was tested with 1, 2, 4, and 8 threads across the tested configurations.

## 4. Race-Condition Prevention

The implementation avoids race conditions by assigning independent pixel iterations to different threads.

### Background computation

- Each iteration writes to a distinct `background[p]` location.
- The accumulation variable `sum` is local to the pixel iteration.
- No two threads write to the same background element.
- No atomic operation or critical section is required.

### Mask computation

- Each thread writes to distinct pixel/frame positions in the output mask array.
- The background array is read-only during mask generation.
- The output indexing gives each pixel/frame pair a unique destination.

The `parallel for` construct provides an implicit barrier at the end of each parallel region. Image loading and saving remain in the existing project infrastructure and are not parallelized by this implementation.

## 5. Scheduling Strategy

The implementation uses:

```cpp
#pragma omp parallel for schedule(runtime)
```

This lets the scheduling policy be selected through the `OMP_SCHEDULE` environment variable without editing or rebuilding the source.

### 5.1 Static scheduling

Static scheduling assigns loop iterations to threads before execution. It generally has low scheduling overhead and is often suitable when iterations have similar workloads.

```powershell
$env:OMP_SCHEDULE = "static"
```

### 5.2 Dynamic scheduling

Dynamic scheduling lets threads request additional chunks as they finish their current work. It can improve load distribution in workloads with uneven iteration costs, but it introduces scheduling overhead.

```powershell
$env:OMP_SCHEDULE = "dynamic,256"
```

The chunk size refers to outer-loop pixel iterations, not bytes or frames. For example, `dynamic,256` assigns chunks of 256 pixel iterations.

## 6. Correctness Verification

Correctness was checked by comparing Sequential and OpenMP output files using SHA256 hashes. The comparison checked file names and hashes to verify that corresponding outputs were byte-for-byte identical.

### 6.1 Tested configurations

| Dataset | Resolution | Frames | OpenMP threads | Result |
|---|---:|---:|---:|---|
| `odd_10` | 1001 × 601 | 10 | 1 | PASS |
| `odd_10` | 1001 × 601 | 10 | 2 | PASS |
| `odd_10` | 1001 × 601 | 10 | 4 | PASS |
| `medium_50` | 640 × 480 | 50 | 8 | PASS |
| `large_50` | 1280 × 720 | 50 | 8 | PASS |

For `medium_50` and `large_50`, all 51 output files (one background image and 50 masks) matched exactly. The `odd_10` comparisons also passed for 1, 2, and 4 threads.

### 6.2 Correctness conclusion

The OpenMP implementation generated exactly the same output files as the Sequential implementation for all tested datasets and thread configurations. This verifies output equivalence for the tested cases.

## 7. Benchmarking Methodology

Performance measurements were collected using Release x64 builds. Debug builds were used for correctness testing, not for official performance comparisons.

### 7.1 Benchmark configuration

| Parameter | Configuration |
|---|---|
| Operating system | Windows 11 |
| IDE/compiler environment | Visual Studio 2022 |
| Architecture | x64 |
| Benchmark build | Release |
| Correctness build | Debug |
| OpenMP implementation | MSVC OpenMP |
| Threshold | 30 |
| OpenMP worker count for main comparisons | 8 |
| Repeats per invocation | 5 |
| Output argument | `none` |

Using `none` as the output argument disables result saving during benchmarking, so the measured time focuses on the algorithm rather than output-file writing.

### 7.2 Benchmark datasets

| Dataset | Resolution | Frames | Total pixels |
|---|---:|---:|---:|
| `medium_50` | 640 × 480 | 50 | 307,200 |
| `large_50` | 1280 × 720 | 50 | 921,600 |

### 7.3 Timing metrics

The benchmark reports average and best execution times in milliseconds. Aggregate comparisons in this document use the mean of the available run-level average timings. Best timings are reported separately and are not mixed into average-based speedup calculations.

## 8. Performance Results

### 8.1 `large_50` – Sequential versus OpenMP

Dataset: 1280 × 720, 50 frames, 921,600 pixels, threshold 30. OpenMP runs used 8 threads.

**Sequential baseline**

```text
RESULT,seq,large_50,1280,720,50,1,30,148.608,144.571
```

- Average: 148.608 ms
- Best: 144.571 ms

**OpenMP static scheduling**

Three runs were explicitly performed with `OMP_SCHEDULE="static"`:

| Run | Average (ms) | Best (ms) |
|---|---:|---:|
| 1 | 40.753 | 37.642 |
| 2 | 43.189 | 41.263 |
| 3 | 36.362 | 35.238 |
| **Mean average** | **40.102** | — |

An earlier run measured 42.469 ms average and 40.361 ms best while `OMP_SCHEDULE` was unset. Its runtime scheduling policy was not confirmed, so it is recorded separately and excluded from the explicit-static aggregate.

**OpenMP dynamic scheduling – chunk 256**

| Run | Average (ms) | Best (ms) |
|---|---:|---:|
| 1 | 27.605 | 26.498 |
| 2 | 27.507 | 26.116 |
| 3 | 33.129 | 31.705 |
| 4 | 33.124 | 31.710 |
| 5 | 33.428 | 32.144 |
| **Mean average** | **30.958** | — |

**Summary**

| Implementation | Average (ms) |
|---|---:|
| Sequential | 148.608 |
| OpenMP Static – 8 threads | 40.102 |
| OpenMP Dynamic,256 – 8 threads | **30.958** |

Among these measured configurations, `dynamic,256` had the lowest aggregate average execution time.

### 8.2 `medium_50` – Sequential versus OpenMP

Dataset: 640 × 480, 50 frames, 307,200 pixels, threshold 30. OpenMP runs used 8 threads.

| Implementation | Average (ms) | Best (ms) |
|---|---:|---:|
| Sequential | 67.307 | 66.676 |
| OpenMP Static – 8 threads | 13.249 | 12.508 |
| OpenMP Dynamic,256 – 8 threads | **10.215** | **10.053** |

There was one five-repeat benchmark invocation for each configuration on this dataset. These are individual invocation results, not aggregates across multiple separate invocations.

## 9. Scheduling and Chunk-Size Experiments

Chunk-size experiments were conducted on `large_50` using Release x64, 8 threads, threshold 30, and 5 repeats per invocation.

### 9.1 Dynamic chunk-size comparison

| Scheduling policy | Chunk size | Average (ms) | Best (ms) |
|---|---:|---:|---:|
| Dynamic | 64 | 34.234 | 33.561 |
| Dynamic | 256 | **27.605** | **26.498** |
| Dynamic | 1024 | 34.409 | 33.624 |
| Dynamic | 4096 | 33.072 | 32.285 |

The initial chunk-size comparison showed the best result with `dynamic,256`. Additional `dynamic,256` runs were collected to investigate run-to-run variation; their average timings ranged from approximately 27.5 ms to 33.4 ms.

### 9.2 Scheduling interpretation

The measured results showed that `dynamic,256` was faster than explicit static scheduling on both tested datasets. This is an experimental observation for the current machine and test conditions, not a universal rule.

The workload per pixel is broadly similar, so static scheduling may also be expected to perform well. Results can be affected by scheduling overhead, CPU resource availability, operating-system scheduling, processor frequency and temperature, background activity, and memory/cache behavior.

## 10. Speedup and Parallel Efficiency

The calculations below consistently use average execution times.

\[
Speedup = \frac{T_{Sequential}}{T_{Parallel}}
\]

\[
Efficiency = \frac{Speedup}{P}\times100
\]

where `P` is the number of OpenMP threads (8 in these comparisons).

### 10.1 `large_50`

Sequential average: 148.608 ms.

| Implementation | Average (ms) | Speedup | Efficiency |
|---|---:|---:|---:|
| Sequential | 148.608 | 1.00× | N/A |
| OpenMP Static – 8 threads | 40.102 | 3.71× | 46.3% |
| OpenMP Dynamic,256 – 8 threads | 30.958 | **4.80×** | **60.0%** |

### 10.2 `medium_50`

Sequential average: 67.307 ms.

| Implementation | Average (ms) | Speedup | Efficiency |
|---|---:|---:|---:|
| Sequential | 67.307 | 1.00× | N/A |
| OpenMP Static – 8 threads | 13.249 | 5.08× | 63.5% |
| OpenMP Dynamic,256 – 8 threads | 10.215 | **6.59×** | **82.4%** |

### 10.3 Interpretation

OpenMP reduced execution time compared with the Sequential baseline on both datasets. The measured speedups were higher for `medium_50` than for `large_50` in these experiments. These results should be interpreted in the context of the tested hardware, build configuration, datasets, and benchmark procedure.

## 11. Important Experimental Notes

- **Run-to-run variation:** `large_50` Dynamic,256 average timings ranged from approximately 27.5 ms to 33.4 ms across the five collected invocations.
- **Average versus best:** speedup and efficiency in this handoff use average timings. Best timings are supplementary measurements.
- **Debug versus Release:** Debug measurements were not used for performance conclusions. Use Release x64 for benchmarking.
- **Unset runtime schedule:** the run collected with `OMP_SCHEDULE` unset is not labelled as explicit static or dynamic because the selected runtime default was not recorded.
- **Benchmark scope:** the `none` output argument was used to exclude result saving from the timed execution.

## 12. Reproducing the Experiments

All commands below assume the current working directory is `HPC_ProjectTemplate`.

### 12.1 Sequential benchmark

```powershell
..\x64\Release\BG_Sequential.exe ..\Data\Input\large_50 30 1 none 5
```

### 12.2 OpenMP static benchmark

```powershell
$env:OMP_SCHEDULE = "static"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5
```

### 12.3 OpenMP dynamic benchmark

```powershell
$env:OMP_SCHEDULE = "dynamic,256"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5
```

### 12.4 Chunk-size experiments

```powershell
$env:OMP_SCHEDULE = "dynamic,64"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5

$env:OMP_SCHEDULE = "dynamic,256"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5

$env:OMP_SCHEDULE = "dynamic,1024"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5

$env:OMP_SCHEDULE = "dynamic,4096"
..\x64\Release\BG_OpenMP.exe ..\Data\Input\large_50 30 8 none 5
```

Clear the environment variable when finished:

```powershell
Remove-Item Env:OMP_SCHEDULE
```

### 12.5 Correctness comparison

Correctness runs should use Debug builds and separate output directories. For example:

```powershell
..\x64\Debug\BG_Sequential.exe ..\Data\Input\medium_50 30 1 ..\Data\OutPut\medium_50_seq

..\x64\Debug\BG_OpenMP.exe ..\Data\Input\medium_50 30 8 ..\Data\OutPut\medium_50_omp
```

The generated output files can then be compared by file name and SHA256 hash. The same process applies to other datasets.

## 13. Integration Notes for the Team

1. Preserve the existing function signatures.
2. Do not modify the shared `FrameSet` data layout.
3. Preserve pixel-major indexing.
4. Ensure the OpenMP source is compiled with OpenMP enabled.
5. Use Release x64 builds for performance comparisons.
6. Use identical input datasets and thresholds when comparing Sequential, OpenMP, and MPI.
7. Keep input loading and output saving outside the measured computational region when following this benchmark methodology.
8. Use consistent timing and repeat settings across implementations.

**Recommended tested OpenMP setting:**

```powershell
$env:OMP_SCHEDULE = "dynamic,256"
```

The source should retain `schedule(runtime)` so alternative policies can be tested without rebuilding.

## 14. Remaining Team-Level Work

| Task | Responsibility |
|---|---|
| Integrate OpenMP with the final project | Team |
| Verify MPI correctness | MPI developer |
| Run consistent Sequential/OpenMP/MPI comparisons | Benchmarking lead |
| Test additional datasets and worker counts | Benchmarking lead / team |
| Evaluate scaling across configurations | Benchmarking lead |
| Compare execution time across implementations | Benchmarking lead |
| Prepare final report and performance graphs | Report / benchmarking lead |
| Capture final application screenshots | Team |
| Verify final submission structure | Team |

The current OpenMP measurements cover `medium_50` and `large_50`, with 8 threads for the main Sequential-versus-OpenMP comparisons. Additional tests may be required if the final report requests broader scaling analysis.

## 15. Final Conclusion

The OpenMP implementation parallelizes background estimation and foreground-mask generation by distributing independent pixel iterations among multiple threads. It avoids race conditions through per-pixel independent computation and preserves the existing data layout and algorithmic formulas.

Correctness was verified against the Sequential implementation using SHA256 output comparisons across five tested configurations. Release-mode performance experiments showed lower execution times with OpenMP on both the medium and large datasets.

Among the tested scheduling configurations, Dynamic Scheduling with a chunk size of 256 achieved the lowest measured average execution time. This is the best-performing tested configuration on the measured environment; it should not be generalized beyond the tested conditions without further benchmarking.

**The OpenMP implementation, correctness verification, and initial performance benchmarking are complete and ready for team integration.**

## 16. Handoff Checklist

- [x] Latest `openmp_bg.cpp` committed and pushed to the shared repository.
- [x] OpenMP implementation builds in Debug and Release x64.
- [x] Correctness results shared with the team.
- [x] Sequential and OpenMP benchmark results documented.
- [x] Scheduling and chunk-size experiments documented.
- [x] Raw benchmark measurements provided in `OpenMP_Raw_Results.csv`.
- [x] Benchmarking lead can use the raw results for integration and comparison.
- [ ] Final integrated Sequential/OpenMP/MPI comparison completed by the team.
- [ ] Final project report and submission package completed by the team.

**Handoff owner:** Omar Ahmed Abouraia  
**Component:** OpenMP  
**Implementation status:** Completed  
**Handoff status:** Ready for team integration
