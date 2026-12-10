#!/usr/bin/env python3
"""Analysis probe: try to separate the two effects folded into the raw ratio.

The headline Python-vs-C++ ratio conflates:
  (a) compiled native C++ code versus the CPython interpreter, and
  (b) bytecode dispatch versus AST tree-walking.

Neither implementation in this repo can separate those on its own, because both
differ at the same time. This script adds a third data point that holds the host
fixed: the same three workloads written as ordinary Python, executed by
CPython's own *bytecode* VM.

    tree-walk (CPython, AST)  --(b)-->  native Python (CPython, bytecode)
    native Python (CPython)   --(a)-->  custom_lang (compiled C++, bytecode)

That factorisation is approximate, not exact -- see the caveats in
VM_BENCHMARK.md. It is reported as a decomposition attempt, not a measurement
of (b) in isolation.

It also reports what fraction of tree-walk time is spent purely in visitor
dispatch (`NodeVisitor.visit` builds a method-name string and calls getattr on
every single AST node), which is an architectural cost with no bytecode
analogue.

Usage:
    python3 benchmarks/isolate_overhead.py [--repeat 7]
"""

from __future__ import annotations

import argparse
import cProfile
import json
import pstats
import sys
import time
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT))

RESULTS_DIR = REPO_ROOT / "benchmarks" / "results"

FIB_N = 27
LOOP_N = 600_000
CLOSURE_N = 600_000

# Scaled-down inputs for profiling only. cProfile adds large per-call overhead,
# so the fractions below are computed on a smaller but structurally identical run.
#
# Factor to scale profiled AST node counts up to the real benchmark size.
# Exact for the two loop benchmarks (60k -> 600k iterations). Approximate for
# fib, where it is the ratio of total calls, fib(27)/fib(21) = 635621/35421;
# the leaf-to-internal call mix shifts very slightly with n.
PROFILE_SCALE = {"fib": 635621 / 35421, "loop": 10.0, "closure": 10.0}

PROFILE_SOURCES = {
    "fib": "fun fib(n) {\n if (n < 2) { return n; }\n return fib(n - 1) + fib(n - 2);\n}\nprint fib(21);\n",
    "loop": "var i = 0;\nvar acc = 0;\nwhile (i < 60000) {\n acc = acc + i * 3 - 1;\n"
            " if (acc > 1000000000) { acc = acc - 1000000000; }\n i = i + 1;\n}\nprint acc;\n",
    "closure": "fun makeCounter() {\n var count = 0;\n fun step(amount) {\n count = count + amount;\n"
               " return count;\n }\n return step;\n}\nvar bump = makeCounter();\nvar i = 0;\nvar last = 0;\n"
               "while (i < 60000) {\n last = bump(2);\n i = i + 1;\n}\nprint last;\n",
}


# --- native CPython equivalents (same algorithm, same operation counts) -------

def native_fib() -> int:
    def fib(n: int) -> int:
        if n < 2:
            return n
        return fib(n - 1) + fib(n - 2)
    return fib(FIB_N)


def native_loop() -> int:
    i = 0
    acc = 0
    while i < LOOP_N:
        acc = acc + i * 3 - 1
        if acc > 1000000000:
            acc = acc - 1000000000
        i = i + 1
    return acc


def native_closure() -> int:
    def make_counter():
        count = 0

        def step(amount: int) -> int:
            nonlocal count
            count = count + amount
            return count
        return step

    bump = make_counter()
    i = 0
    last = 0
    while i < CLOSURE_N:
        last = bump(2)
        i = i + 1
    return last


NATIVE = {"fib": native_fib, "loop": native_loop, "closure": native_closure}
# Values the tree-walk interpreter prints, used to confirm the native versions
# really compute the same thing.
EXPECTED = {"fib": 196418, "loop": 998500000, "closure": 1200000}


def median(values: list[float]) -> float:
    ordered = sorted(values)
    mid = len(ordered) // 2
    if len(ordered) % 2:
        return ordered[mid]
    return (ordered[mid - 1] + ordered[mid]) / 2


def time_native(name: str, repeat: int) -> dict:
    func = NATIVE[name]
    sys.setrecursionlimit(10000)
    func()  # warm-up
    samples = []
    for _ in range(repeat):
        start = time.perf_counter()
        result = func()
        samples.append(time.perf_counter() - start)
    if result != EXPECTED[name]:
        sys.exit(f"[{name}] native Python produced {result}, expected {EXPECTED[name]}")
    return {"median": median(samples), "min": min(samples), "max": max(samples),
            "samples": samples}


def profile_treewalk(name: str) -> dict:
    """Return the share of tree-walk time spent in visitor dispatch."""
    from interpreter.runner import run_source

    source = PROFILE_SOURCES[name]
    profiler = cProfile.Profile()
    profiler.enable()
    run_source(source, output=open("/dev/null", "w"))
    profiler.disable()

    stats = pstats.Stats(profiler)
    total = sum(entry[2] for entry in stats.stats.values())
    dispatch = 0.0
    ast_node_visits = 0
    for key, entry in stats.stats.items():
        func_name = key[2]
        if func_name == "visit" and key[0].endswith("runtime.py"):
            dispatch += entry[2]
            # entry = (primitive_calls, total_calls, tottime, cumtime, callers);
            # `visit` is recursive, so the total call count is the node count.
            ast_node_visits = entry[1]
        elif "getattr" in func_name:
            dispatch += entry[2]
    return {
        "total_tottime_s": total,
        "dispatch_tottime_s": dispatch,
        "dispatch_fraction": dispatch / total if total else 0.0,
        "ast_node_visits": ast_node_visits,
        "profile_scale_factor": PROFILE_SCALE[name],
        "ast_node_visits_at_full_scale": ast_node_visits * PROFILE_SCALE[name],
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repeat", type=int, default=7)
    args = parser.parse_args()

    raw_path = RESULTS_DIR / "raw_timings.json"
    if not raw_path.exists():
        sys.exit("run benchmarks/run_benchmarks.py first")
    raw = json.loads(raw_path.read_text())
    by_name = {s["benchmark"]: s for s in raw["summaries"]}

    report = {"environment": raw["environment"], "benchmarks": {}}

    for name in ("fib", "loop", "closure"):
        native = time_native(name, args.repeat)
        profile = profile_treewalk(name)

        # Execution time with each runtime's own fixed startup cost removed.
        treewalk = by_name[name]["python"]["median_minus_startup"]
        cpp = by_name[name]["cpp"]["median_minus_startup"]

        entry = {
            "treewalk_exec_s": treewalk,
            "native_cpython_s": native["median"],
            "cpp_vm_exec_s": cpp,
            "total_ratio": treewalk / cpp,
            # Closest available proxy for (b): AST walking vs bytecode dispatch
            # with the host held fixed at CPython. Still not clean -- see below.
            "treewalk_over_native_cpython": treewalk / native["median"],
            # NOT effect (a). A value below 1.0 means this C++ VM is *slower*
            # than CPython running the equivalent native program, which is what
            # actually happens here and is why the naive
            # (a) x (b) = total factorisation does not hold.
            "native_cpython_over_cpp": native["median"] / cpp,
            "native_samples": native["samples"],
            "profile": profile,
            # Cost of one AST node visit in the tree-walk interpreter, the unit
            # of work a bytecode VM replaces with a single dispatched opcode.
            "treewalk_ns_per_ast_node":
                treewalk / profile["ast_node_visits_at_full_scale"] * 1e9,
        }
        report["benchmarks"][name] = entry

        print(f"[{name}]")
        print(f"  tree-walk exec        {treewalk:8.4f}s")
        print(f"  native CPython        {native['median']:8.4f}s")
        print(f"  C++ VM exec           {cpp:8.4f}s")
        print(f"  measured speedup      {entry['total_ratio']:8.1f}x  "
              f"(tree-walk / C++ VM)")
        print(f"  AST-walk penalty      {entry['treewalk_over_native_cpython']:8.1f}x  "
              f"(tree-walk / native CPython, host held fixed)")
        print(f"  C++ VM vs CPython     {entry['native_cpython_over_cpp']:8.2f}x  "
              f"(<1 means the C++ VM is SLOWER than native CPython)")
        print(f"  visitor dispatch      {profile['dispatch_fraction'] * 100:8.1f}% "
              f"of tree-walk time ({profile['ast_node_visits']} AST node visits profiled)")
        print(f"  AST nodes @ full size {profile['ast_node_visits_at_full_scale']:12,.0f}"
              f"  -> {entry['treewalk_ns_per_ast_node']:6.1f} ns per node")

    out = RESULTS_DIR / "isolation.json"
    out.write_text(json.dumps(report, indent=2) + "\n")
    print(f"\nwrote {out.relative_to(REPO_ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
