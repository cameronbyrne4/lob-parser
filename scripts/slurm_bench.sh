#!/usr/bin/env bash
set -euo pipefail

# Slurm batch script to build + run Google Benchmark on a compute node.
# Usage:
#   sbatch scripts/slurm_bench.sh

#SBATCH --job-name=lob-bench
#SBATCH --output=benchmarks/slurm-%j.out
#SBATCH --error=benchmarks/slurm-%j.err
#SBATCH --time=00:10:00
#SBATCH --cpus-per-task=1
#SBATCH --mem=2G

echo "== Environment =="
date
hostname
uname -a || true

if command -v lscpu >/dev/null 2>&1; then
  lscpu || true
fi

echo
echo "== Build =="

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

# If your cluster uses modules, uncomment and edit as needed.
# module purge
# module load cmake ninja llvm

BUILD_DIR="build/hpc-release-${SLURM_JOB_ID:-manual}"
cmake -S . -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --target lob-bench

echo
echo "== Run =="

mkdir -p benchmarks

"$BUILD_DIR/lob-bench" --benchmark_format=console \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true \
  | tee "benchmarks/hpc-${SLURM_JOB_ID:-manual}.txt"

"$BUILD_DIR/lob-bench" --benchmark_format=json \
  --benchmark_repetitions=7 --benchmark_report_aggregates_only=true \
  > "benchmarks/hpc-${SLURM_JOB_ID:-manual}.json"

echo
echo "Wrote:"
echo "  benchmarks/hpc-${SLURM_JOB_ID:-manual}.txt"
echo "  benchmarks/hpc-${SLURM_JOB_ID:-manual}.json"

