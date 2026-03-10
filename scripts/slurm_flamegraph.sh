#!/usr/bin/env bash
set -euo pipefail

# Slurm batch script to generate a flamegraph from a benchmark run.
# Prereqs on the cluster node:
#   - perf (linux-tools) installed and usable for user profiling
#   - Brendan Gregg FlameGraph tools cloned at: ~/FlameGraph
#
# Usage:
#   sbatch scripts/slurm_flamegraph.sh
#
# Output:
#   docs/flamegraph-bm_decode_add_order-<jobid>.svg

#SBATCH --job-name=lob-flame
#SBATCH --output=benchmarks/slurm-flame-%j.out
#SBATCH --error=benchmarks/slurm-flame-%j.err
#SBATCH --time=00:10:00
#SBATCH --cpus-per-task=1
#SBATCH --mem=2G

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

BUILD_DIR="build/hpc-release-${SLURM_JOB_ID:-manual}"

mkdir -p benchmarks docs

if [[ ! -x "$BUILD_DIR/lob-bench" ]]; then
  echo "Missing $BUILD_DIR/lob-bench. Build it first (e.g. run scripts/slurm_bench.sh)." >&2
  exit 1
fi

if ! command -v perf >/dev/null 2>&1; then
  echo "perf not found on PATH. Ask CSC support how to enable perf on compute nodes." >&2
  exit 1
fi

FLAMEGRAPH_DIR="${FLAMEGRAPH_DIR:-$HOME/FlameGraph}"
if [[ ! -d "$FLAMEGRAPH_DIR" ]]; then
  echo "FlameGraph tools not found at $FLAMEGRAPH_DIR" >&2
  echo "Clone them once: git clone https://github.com/brendangregg/FlameGraph \"$FLAMEGRAPH_DIR\"" >&2
  exit 1
fi

echo "Recording perf samples..."
perf record -g -F 999 -- \
  "$BUILD_DIR/lob-bench" \
    --benchmark_filter=BM_DecodeAddOrder \
    --benchmark_repetitions=1 \
    --benchmark_report_aggregates_only=true

OUT_SVG="docs/flamegraph-bm_decode_add_order-${SLURM_JOB_ID:-manual}.svg"
echo "Generating flamegraph SVG at $OUT_SVG"
perf script \
  | "$FLAMEGRAPH_DIR/stackcollapse-perf.pl" \
  | "$FLAMEGRAPH_DIR/flamegraph.pl" \
  > "$OUT_SVG"

echo "Done: $OUT_SVG"

