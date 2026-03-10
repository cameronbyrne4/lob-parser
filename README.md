## lob-parser

Low-latency NASDAQ ITCH 5.0 **decoder** + limit order book (**LOB**) engine in **C++20**, with optional Python bindings and a lightweight visualization layer.

This README is intentionally written as both:

- **A typical project README** (what it is, how to build/run), and
- **A mini project report** (benchmark methodology, results, and lessons learned running on an HPC cluster).

---

## What this repo contains

- **C++ core**: decoder + LOB engine (`include/`, `src/`)
- **Benchmarks**: Google Benchmark microbenchmarks (`tools/lob_bench.cpp`)
- **Replay tool** (optional): gzip-framed ITCH replay if `zlib` is available (`tools/lob_replay.cpp`)
- **Python + viz** (optional): bindings + frontend (`lob_viz/`, `frontend/`)

---

## Build & test (macOS / local dev)

### Prereqs

- CMake 3.25+
- Ninja (recommended on macOS)
- A C++20 compiler (Apple Clang is fine)
- Google Benchmark (via Homebrew or vcpkg)

### Configure + build (Release)

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
ctest --test-dir build/release --output-on-failure
```

---

## Benchmarking

### Benchmarks implemented

The benchmark binary is `lob-bench` (built only when Google Benchmark is found).

Current microbenchmarks (see `tools/lob_bench.cpp`):

- `**BM_DecodeAddOrder**`: decode a synthetic 36-byte ITCH Add Order (`'A'`) message.
- `**BM_LOBEngineAddOrder**`: full hot-path update: decode + order map insert + ladder update via `engine.process_message`.

### Why these two tests?

- **Decoder-only** isolates parsing and endian/timestamp handling.
- **Engine end-to-end** measures what matters in practice: the full book update hot path.

### How results are recorded

All benchmark runs are captured as JSON under `benchmarks/`:

- `benchmarks/baseline.json`: earlier local reference run
- `benchmarks/current.json`: latest local run (7 repetitions + aggregates)
- `benchmarks/hpc-20260310-021608.json`: Pod compute-node run (7 repetitions + aggregates)

Google Benchmark reports time in **ns/op**. We also compute an approximate throughput:

\text{msgs/sec} \approx \frac{1e9}{\text{ns/op}}


---

## Local results (Apple Silicon / macOS)

### Run command

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target lob-bench

./build/release/lob-bench --benchmark_format=console \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true
./build/release/lob-bench --benchmark_format=json \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true \
  > benchmarks/current.json
```

### Results (from `benchmarks/current.json`)

**Host**: `Camerons-MacBook-Air.local` (Apple M3)  
**Date**: 2026-03-10  
**Repetitions**: 7 (mean/median/stddev/cv recorded)


| Benchmark              | Mean (ns/op) | Median (ns/op) | Stddev (ns) | CV     | Approx throughput (mean) |
| ---------------------- | ------------ | -------------- | ----------- | ------ | ------------------------ |
| `BM_DecodeAddOrder`    | 1.967        | 1.971          | 0.0147      | 0.746% | ~508M msgs/sec           |
| `BM_LOBEngineAddOrder` | 4.828        | 4.828          | 0.00636     | 0.132% | ~207M msgs/sec           |


Notes:

- macOS may warn about CPU frequency/thread affinity metadata; the **timings** are still meaningful, but metadata may be incomplete.

### Baseline (older local reference)

From `benchmarks/baseline.json` (2026-03-04, single repetition):

- `BM_DecodeAddOrder`: 1.843 ns/op
- `BM_LOBEngineAddOrder`: 4.999 ns/op

This shows measurable improvement on the engine hot path between baseline and current local run.

---

## HPC results (UCSB CSC Pod cluster)

This section documents the real-world HPC workflow and what I learned getting reliable measurements on a shared cluster.

### 0) Account security (first login)

Immediately after first login:

```bash
yppasswd
umask 077
chmod -R go-rwx ~
```

Why:

- HPC systems are multi-user; default permissions can make your files readable by other users.
- `umask 077` makes new files private; the `chmod` sweep protects existing files.

### 1) Login

Off-campus access required VPN. After enabling VPN:

```bash
ssh <your-username>@pod-login1.cnsi.ucsb.edu
```

### 2) “Works on login node” is not “works on compute node”

An early attempt to submit a Slurm job that *built* the project failed because the compute node environment didn’t have `cmake` on `PATH`:

- Evidence: `slurm-170548.out` ends with `cmake: command not found`.

Learning:

- The login node often has developer tools available by default.
- Compute nodes may require explicit `module load ...` or using a self-contained toolchain.

### 3) Toolchain: vcpkg in $HOME (portable, non-root)

Pod didn’t have GoogleTest/Google Benchmark CMake packages available by default, so the CMake configure step failed until dependencies were installed via vcpkg and the toolchain file was passed explicitly:

```bash
export VCPKG_ROOT=$HOME/vcpkg
cmake -S . -B build/release \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/release --target lob-bench
```

### 4) Benchmark execution on compute nodes (correct way)

Instead of rebuilding inside Slurm (tooling differences), the benchmark binary built in the shared filesystem was executed on a compute node via `srun`:

```bash
srun -p batch -N 1 -n 1 \
  ./build/release/lob-bench \
    --benchmark_format=console \
    --benchmark_repetitions=7 \
    --benchmark_report_aggregates_only=true

srun -p batch -N 1 -n 1 \
  ./build/release/lob-bench \
    --benchmark_format=json \
    --benchmark_repetitions=7 \
    --benchmark_report_aggregates_only=true \
    > benchmarks/hpc-20260310-021608.json
```

### Results (from `benchmarks/hpc-20260310-021608.json`)

**Host**: `node26` (Pod compute node)  
**CPU**: Intel Xeon Gold 6148 (2 sockets, 80 logical CPUs visible)  
**Date**: 2026-03-10  
**Repetitions**: 7 (mean/median/stddev/cv recorded)  
**Load average during run**: ~39 (shared system contention is real)


| Benchmark              | Mean (ns/op) | Median (ns/op) | Stddev (ns) | CV     | Approx throughput (mean) |
| ---------------------- | ------------ | -------------- | ----------- | ------ | ------------------------ |
| `BM_DecodeAddOrder`    | 5.650        | 5.636          | 0.0306      | 0.542% | ~177M msgs/sec           |
| `BM_LOBEngineAddOrder` | 30.53        | 30.52          | 0.218       | 0.714% | ~32.8M msgs/sec          |


Interpretation:

- Absolute ns/op differs from Apple Silicon due to microarchitecture, toolchain, and system load.
- The **CV values are small** for both benchmarks, suggesting the harness is stable even under contention.
- The compute-node run is the correct reference for “HPC performance” claims.

### Flamegraphs (status)

`perf` was not usable on Pod under current policy, and gperftools CPU-profiler linking wasn’t straightforward in this environment. Flamegraphs are therefore treated as “best effort” and not required for credible benchmark reporting here.

If you need flamegraphs on Pod, the recommended approach is to ask CSC support for the cluster-approved profiling workflow (many clusters restrict `perf` for security).

---

## Reproducing results quickly

### Local (macOS)

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --target lob-bench
./build/release/lob-bench --benchmark_format=json \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true \
  > benchmarks/current.json
```

### Pod (HPC)

```bash
srun -p batch -N 1 -n 1 ./build/release/lob-bench --benchmark_format=json \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true \
  > benchmarks/hpc-$(date +%Y%m%d-%H%M%S).json
```

---

## Acknowledgements

When using UCSB CSC resources (Pod/Knot/Braid/Braid2), one must acknowledge the facility as requested by the CSC documentation. This is the acknowledgement. Shoutout CSC!