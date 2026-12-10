#!/usr/bin/env python3
"""Run the VM benchmark suite and emit raw timings as JSON and CSV.

For every benchmark this script:

1. runs the Python dialect and the C++ dialect once each and refuses to
   continue unless their stdout is byte-identical;
2. performs WARMUP untimed runs per runtime;
3. performs RUNS timed runs per runtime, measuring total wall-clock time of
   the whole process (spawn + read + lex + parse + compile + execute + exit).

Nothing is averaged or filtered here. Every individual sample is written out
so the summary in VM_BENCHMARK.md can be recomputed from the raw data.

Usage:
    python3 benchmarks/run_benchmarks.py [--runs 7] [--warmup 2]
"""

from __future__ import annotations

import argparse
import csv
import json
import platform
import shutil
import subprocess
import sys
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
BENCH_DIR = REPO_ROOT / "benchmarks"
RESULTS_DIR = BENCH_DIR / "results"
BUILD_DIR = REPO_ROOT / "cpp" / "build-release"
CPP_BINARY = BUILD_DIR / "custom_lang"

# name -> (python source, cpp source, kind)
# "startup" is not a workload; it is the fixed-cost baseline used to separate
# process/parse overhead from actual execution time.
BENCHMARKS = [
    ("startup", "startup.txt", "startup.lang", "baseline"),
    ("fib", "fib.txt", "fib.lang", "workload"),
    ("loop", "loop.txt", "loop.lang", "workload"),
    ("closure", "closure.txt", "closure.lang", "workload"),
]


def build_cpp() -> None:
    """Configure and build the C++ VM in Release mode."""
    cmake = shutil.which("cmake")
    if cmake is None:
        sys.exit("cmake not found on PATH")
    print("Building C++ VM (Release)...", file=sys.stderr)
    subprocess.run(
        [cmake, "-S", str(REPO_ROOT / "cpp"), "-B", str(BUILD_DIR),
         "-DCMAKE_BUILD_TYPE=Release"],
        check=True, stdout=subprocess.DEVNULL,
    )
    subprocess.run(
        [cmake, "--build", str(BUILD_DIR), "--parallel", "--target", "custom_lang"],
        check=True, stdout=subprocess.DEVNULL,
    )


def command_for(runtime: str, source: Path) -> list[str]:
    if runtime == "python":
        return [sys.executable, str(REPO_ROOT / "spi.py"), str(source)]
    return [str(CPP_BINARY), str(source)]


def run_once(cmd: list[str]) -> tuple[float, str]:
    """Run cmd, returning (wall-clock seconds, stdout)."""
    start = time.perf_counter()
    completed = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.perf_counter() - start
    if completed.returncode != 0:
        sys.exit(f"{' '.join(cmd)} exited {completed.returncode}\n{completed.stderr}")
    return elapsed, completed.stdout


def median(values: list[float]) -> float:
    ordered = sorted(values)
    mid = len(ordered) // 2
    if len(ordered) % 2:
        return ordered[mid]
    return (ordered[mid - 1] + ordered[mid]) / 2


def environment_info() -> dict:
    def capture(cmd: list[str]) -> str:
        try:
            out = subprocess.run(cmd, capture_output=True, text=True, check=True)
            return out.stdout.strip().splitlines()[0]
        except Exception:
            return "unavailable"

    cpu = capture(["sysctl", "-n", "machdep.cpu.brand_string"])
    if cpu == "unavailable":
        cpu = platform.processor() or "unknown"

    cxx_version = "unavailable"
    try:
        out = subprocess.run(["c++", "--version"], capture_output=True, text=True, check=True)
        cxx_version = out.stdout.strip().splitlines()[0]
    except Exception:
        pass

    build_type = "unknown"
    cache = BUILD_DIR / "CMakeCache.txt"
    if cache.exists():
        for line in cache.read_text().splitlines():
            if line.startswith("CMAKE_BUILD_TYPE:"):
                build_type = line.split("=", 1)[1]

    return {
        "os": f"{platform.system()} {platform.release()} ({capture(['sw_vers', '-productVersion'])})",
        "machine": platform.machine(),
        "cpu": cpu,
        "compiler": cxx_version,
        "cmake": capture(["cmake", "--version"]),
        "cmake_build_type": build_type,
        "python": f"{platform.python_implementation()} {platform.python_version()}",
        "python_executable": sys.executable,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--runs", type=int, default=7, help="timed runs per benchmark per runtime")
    parser.add_argument("--warmup", type=int, default=2, help="untimed warm-up runs")
    parser.add_argument("--skip-build", action="store_true")
    args = parser.parse_args()

    if not args.skip_build:
        build_cpp()
    if not CPP_BINARY.exists():
        sys.exit(f"missing C++ binary: {CPP_BINARY}")

    RESULTS_DIR.mkdir(parents=True, exist_ok=True)
    samples: list[dict] = []
    summaries: list[dict] = []

    for name, py_file, cpp_file, kind in BENCHMARKS:
        sources = {
            "python": BENCH_DIR / "python" / py_file,
            "cpp": BENCH_DIR / "cpp" / cpp_file,
        }

        # --- equivalence gate: identical stdout, or we do not time anything ---
        outputs = {rt: run_once(command_for(rt, src))[1] for rt, src in sources.items()}
        if outputs["python"] != outputs["cpp"]:
            sys.exit(
                f"[{name}] dialect outputs differ; refusing to time.\n"
                f"  python: {outputs['python']!r}\n"
                f"  cpp   : {outputs['cpp']!r}"
            )
        print(f"[{name}] outputs match: {outputs['python'].strip()!r}", file=sys.stderr)

        timings: dict[str, list[float]] = {}
        for runtime, src in sources.items():
            cmd = command_for(runtime, src)
            for _ in range(args.warmup):
                run_once(cmd)
            values = []
            for index in range(args.runs):
                elapsed, _ = run_once(cmd)
                values.append(elapsed)
                samples.append({
                    "benchmark": name,
                    "kind": kind,
                    "runtime": runtime,
                    "run_index": index,
                    "seconds": elapsed,
                })
            timings[runtime] = values
            print(f"  {runtime:6s} median {median(values):8.4f}s "
                  f"(min {min(values):.4f} max {max(values):.4f})", file=sys.stderr)

        summaries.append({
            "benchmark": name,
            "kind": kind,
            "expected_output": outputs["python"],
            "python": {
                "median": median(timings["python"]),
                "min": min(timings["python"]),
                "max": max(timings["python"]),
            },
            "cpp": {
                "median": median(timings["cpp"]),
                "min": min(timings["cpp"]),
                "max": max(timings["cpp"]),
            },
            "median_ratio": median(timings["python"]) / median(timings["cpp"]),
        })

    # Startup-adjusted ratios: subtract each runtime's own fixed cost so the
    # remainder is closer to pure execution time.
    baseline = next(s for s in summaries if s["kind"] == "baseline")
    for summary in summaries:
        if summary["kind"] != "workload":
            continue
        py_exec = summary["python"]["median"] - baseline["python"]["median"]
        cpp_exec = summary["cpp"]["median"] - baseline["cpp"]["median"]
        summary["python"]["median_minus_startup"] = py_exec
        summary["cpp"]["median_minus_startup"] = cpp_exec
        summary["startup_adjusted_ratio"] = py_exec / cpp_exec if cpp_exec > 0 else None

    payload = {
        "environment": environment_info(),
        "config": {"runs": args.runs, "warmup": args.warmup},
        "summaries": summaries,
        "samples": samples,
    }

    json_path = RESULTS_DIR / "raw_timings.json"
    json_path.write_text(json.dumps(payload, indent=2) + "\n")

    csv_path = RESULTS_DIR / "raw_timings.csv"
    with csv_path.open("w", newline="") as handle:
        writer = csv.DictWriter(
            handle, fieldnames=["benchmark", "kind", "runtime", "run_index", "seconds"]
        )
        writer.writeheader()
        writer.writerows(samples)

    print(f"\nwrote {json_path.relative_to(REPO_ROOT)} and "
          f"{csv_path.relative_to(REPO_ROOT)}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
