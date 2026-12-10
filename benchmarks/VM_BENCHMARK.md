# C++ Bytecode VM vs Python Tree-Walk Interpreter

A wall-clock comparison of the two execution engines in this repository:

- `spi.py` — the Python tree-walk interpreter (`interpreter/`), which evaluates
  AST nodes directly through a visitor;
- `cpp/build-release/custom_lang` — the C++20 AST-to-bytecode compiler plus
  stack VM, built with `-DCMAKE_BUILD_TYPE=Release`.

**Headline result: the C++ VM executes these three programs 22×–28× faster than
the Python tree-walk interpreter.**

**Read the [Confound](#the-confound-what-this-number-does-not-mean) section
before quoting that number.** It does not measure "bytecode beats tree-walking",
and the [isolation attempt](#trying-to-isolate-the-two-effects) shows the C++ VM
is actually about 5× *slower* than CPython running the same algorithm natively.

---

## The confound: what this number does not mean

The 22×–28× ratio conflates **two independent changes** that were made at the
same time:

| | Python reference | C++ implementation |
| --- | --- | --- |
| **(a) Host execution** | Interpreted by CPython | Compiled to native ARM64 by clang `-O3` |
| **(b) Execution architecture** | AST tree-walking | Bytecode compilation + dispatch loop |

Every benchmark below changes **both at once**. Nothing in the raw ratio
attributes any particular share to (a) or to (b). A tree-walk interpreter
written in C++, or a bytecode VM written in Python, would be needed to vary one
factor at a time, and neither exists in this repository.

So the honest statement of the result is:

> Rewriting this language from a CPython tree-walker to a compiled-C++ bytecode
> VM made these three programs 22×–28× faster.

and **not**:

> Bytecode dispatch is 22×–28× faster than tree-walking.

The second claim is not supported by this data. The section
[Trying to isolate the two effects](#trying-to-isolate-the-two-effects) gets
partway toward it and reports what it can and cannot conclude.

---

## Environment

Captured programmatically by the runner and stored in
[`results/raw_timings.json`](results/raw_timings.json).

| | |
| --- | --- |
| OS | macOS 26.5.2 (Darwin 25.5.0) |
| CPU | Apple M3, arm64, 8 cores |
| Memory | 16 GB |
| Compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| C++ flags | `-O3 -DNDEBUG` (CMake `Release`), C++20 |
| CMake | 4.2.1 |
| Python | CPython 3.12.4 (`/Applications/anaconda/anaconda3/bin/python3`) |

The machine was otherwise idle but is a laptop with active thermal management
and no CPU pinning; see [Limitations](#limitations).

## Methodology

- **Both dialects, verified equal first.** The two implementations have
  different surface syntax, so each benchmark exists twice, in
  [`python/`](python/) and [`cpp/`](cpp/). Before any timing, the runner
  executes both versions once and **aborts if stdout is not byte-identical**.
  Timings are never collected for a pair that disagrees.
- **2 warm-up runs**, discarded, then **9 timed runs** per benchmark per runtime
  (the requirement was ≥7). 72 samples total, all retained in the raw output.
- **Total process wall-clock time** is measured with `time.perf_counter()`
  around `subprocess.run`. This includes process spawn, file read, lex, parse,
  compile, execute, and exit — the whole cost of running the source file.
- **Median and min–max are reported.** No means, and no best-run cherry-picking.
- **Startup/parse overhead** is measured separately by timing a near-empty
  program (`print 0;` / `print(0);`) in each runtime, so the reader can see how
  much of the gap is fixed cost.
- **Neither implementation was tuned.** No compiler flags beyond stock CMake
  `Release`, no source changes to either interpreter, no `-OO`/`-X` flags for
  Python. Both run their normal file-execution path.
- Workloads were sized to run 1–5 s on the slower runtime (Python), which is why
  the C++ times are in the 80–140 ms range.

### Benchmarks

All three use only features both runtimes support: numbers, booleans,
arithmetic, comparisons, variables, blocks, `if`/`else`, `while`, named
functions, exact arity, `return`, and closures.

| Benchmark | Shape | Size | Output |
| --- | --- | --- | --- |
| `fib` | Call-heavy: naive recursive Fibonacci | `fib(27)`, 635,621 calls | `196418` |
| `loop` | Loop-heavy: tight `while` doing integer arithmetic, zero calls | 600,000 iterations | `998500000` |
| `closure` | Closure-heavy: repeatedly invoking a closure that mutates a captured variable | 600,000 invocations | `1200000` |
| `startup` | Baseline: near-empty program | — | `0` |

Neither dialect file carries comments: the Python lexer has no comment support
at all, and adding `//` comments only to the C++ files would give one
implementation extra lexing work.

Division is avoided entirely. The Python interpreter's `/` is integer floor
division (`left // right`) while the C++ VM uses IEEE-754 double division, so a
shared benchmark cannot use it. All values stay integral and well under 2^53, so
Python's arbitrary-precision `int` and the VM's `double` agree exactly.

## Results

Total wall-clock seconds, median of 9 runs, min–max in brackets.

| Benchmark | Python tree-walk | C++ bytecode VM | Speedup (median) |
| --- | --- | --- | --- |
| `fib` (call-heavy) | **2.3036** [2.2607 – 2.4213] | **0.0824** [0.0808 – 0.0993] | **27.9×** |
| `loop` (loop-heavy) | **2.9301** [2.8543 – 2.9792] | **0.1359** [0.1356 – 0.1394] | **21.6×** |
| `closure` (closure-heavy) | **3.3734** [3.3071 – 3.4688] | **0.1227** [0.1221 – 0.1250] | **27.5×** |
| `startup` (near-empty) | **0.0331** [0.0287 – 0.0423] | **0.0019** [0.0017 – 0.0023] | 17.3× |

### Fixed cost vs execution

Startup (process spawn + interpreter init + read + parse of a one-line program)
is **33.1 ms for Python** and **1.9 ms for the C++ VM**. Subtracting each
runtime's own fixed cost gives execution-only time:

| Benchmark | Python exec | C++ exec | Speedup (startup-adjusted) |
| --- | --- | --- | --- |
| `fib` | 2.2706 | 0.0805 | 28.2× |
| `loop` | 2.8971 | 0.1340 | 21.6× |
| `closure` | 3.3404 | 0.1208 | 27.7× |

Fixed cost is **not** driving the result. It is 1.0–1.4 % of Python's total and
1.4–2.3 % of the C++ total, and the adjusted ratios move by at most 0.3×.
Most of Python's 32 ms baseline is CPython interpreter startup and module
imports, not parsing this language — the benchmark sources are 6–19 lines.

## Investigating the outliers

The requirement was to investigate any benchmark whose gap is unexpectedly small
or large before drawing conclusions. Two things stood out.

### `loop` shows the smallest gap (22× vs 28×) — why?

The initial guess — that the loop benchmark is where interpreter dispatch
overhead matters least — is **wrong**. Profiling shows the loop benchmark has
the *highest* visitor-dispatch share of the three (53 % vs 33 % for `fib`).

The real reason is that the loop benchmark is where the tree-walker's per-node
work is **cheapest**, so it has the least to lose:

| Benchmark | AST node visits | Python ns per AST node |
| --- | --- | --- |
| `loop` | 13,200,400 | **220 ns** |
| `closure` | 12,600,190 | **265 ns** |
| `fib` | 7,309,650 | **311 ns** |

`loop` executes entirely in one flat global scope: every `visit_Variable` is a
single dict hit on `Environment.values` with no parent chain to walk, and there
are no function calls at all. `fib` and `closure` pay for machinery per
language-level call that the loop benchmark never touches:

- a fresh `Environment` object allocated per call
  ([runtime.py:57](../interpreter/runtime.py:57));
- `zip(..., strict=True)` parameter binding;
- **an exception raised and caught for every single `return`** —
  `visit_ReturnStatement` raises `ReturnSignal`
  ([runtime.py:123](../interpreter/runtime.py:123)), unwound in
  `UserFunction.call` ([runtime.py:63](../interpreter/runtime.py:63)).

The C++ VM replaces all of that with a frame push and an `OP_RETURN`. So the gap
widens exactly where the tree-walker's per-operation overhead is highest, which
is calls — not where raw dispatch count is highest.

A second contributor: the C++ program executes *more* units of work per
iteration than the Python one. Disassembling `loop.lang` (`custom_lang
--disassemble`) shows **27 bytecode instructions per iteration** on the
non-branching path, against **22 AST node visits** for Python. At 600,000
iterations that is ~16.2 M instructions in 134.0 ms, or **~8.3 ns per dispatched
bytecode instruction** — versus 220 ns per AST node visit.

### `closure` is *faster* than `loop` on the C++ VM (0.123 s vs 0.136 s)

Counter-intuitive, since `closure` does everything `loop` does plus 600,000
function calls. It is not an anomaly: the two loop bodies are not the same size.
`loop`'s body performs four arithmetic operations, two comparisons and two
global stores per iteration (27 instructions), while `closure`'s outer body
performs one call plus one increment. The call is cheap enough on the VM that it
does not make up the difference. On the Python side the ordering reverses
(`closure` is slower), which is exactly the per-call overhead described above.

## Trying to isolate the two effects

[`isolate_overhead.py`](isolate_overhead.py) adds a third data point that holds
the **host fixed**: the same three algorithms written as ordinary Python and run
by CPython's own *bytecode* VM. Output in
[`results/isolation.json`](results/isolation.json).

| Benchmark | Tree-walk exec | Native CPython | C++ VM exec |
| --- | --- | --- | --- |
| `fib` | 2.2706 s | 0.0160 s | 0.0805 s |
| `loop` | 2.8971 s | 0.0250 s | 0.1340 s |
| `closure` | 3.3404 s | 0.0260 s | 0.1208 s |

The intended decomposition was `total ≈ (b) × (a)`, using tree-walk ÷ native
CPython as a proxy for (b) and native CPython ÷ C++ VM as a proxy for (a).
**That factorisation does not hold, and the reason is itself the most
interesting finding:**

- tree-walk ÷ native CPython = **116×–142×**
- native CPython ÷ C++ VM = **0.19×–0.22×** — i.e. **the C++ bytecode VM is
  about 5× slower than CPython** running the equivalent native program.

So the 22×–28× speedup is **not** mainly "compiled C++ is fast". Compiled C++ is
being handed back roughly a factor of 5 by this VM's implementation choices. The
speedup is overwhelmingly explained by the *tree-walk interpreter being
extraordinarily expensive per language operation* — 220–311 ns to visit one AST
node, against ~25 ns for a complete native CPython function call.

Two concrete, measured sources of that expense:

1. **Visitor dispatch: 33 %–53 % of tree-walk runtime.** `NodeVisitor.visit`
   ([runtime.py:69](../interpreter/runtime.py:69)) builds a method-name string
   with `f"visit_{type(node).__name__}"` and calls `getattr` **on every AST node
   visit** — 7.3 M–13.2 M times per benchmark. A bytecode VM has no analogue of
   this; the opcode is already an integer for a `switch`.
2. **Exception-based returns and per-call `Environment` allocation**, as
   described above.

And the reasons the C++ VM gives back its ~5×, read off the hot loop
([vm.cpp:44-58](../cpp/src/vm.cpp:44)):

- every operand is a `std::variant<monostate, bool, double, shared_ptr×3>`, so
  every push/pop branches on the active alternative instead of moving a machine
  word ([value.hpp:17](../cpp/include/value.hpp:17));
- the value stack is a `std::vector<Value>` with capacity checks, not a raw
  pointer;
- the dispatch loop re-reads `frames_.back()` and chases
  `frame.closure->function->chunk` through two `shared_ptr`s **on every
  instruction**;
- it also calls `currentChunk.lineAt(...)` **on every instruction** to keep a
  line number ready for a potential error;
- every constant, global, local and jump target is bounds-checked at runtime.

### What can and cannot be concluded

**Can:** the tree-walk architecture, as implemented here, costs roughly two
orders of magnitude relative to bytecode dispatch *within the same host*
(116×–142×). Roughly 33 %–53 % of that is provably architectural — string-built
visitor dispatch that bytecode simply does not have. That is a real, measured
statement about effect (b), with the host held constant.

**Cannot:** the 116×–142× figure is still not a clean measurement of (b), and I
am not presenting it as one. Native CPython is not interpreting *this* language:
it has no `Environment` chain, no user-level closure objects, no arity checks,
and its locals are array slots rather than dict entries. It is a faster
*algorithm implementation*, not just a faster *dispatch strategy*. It therefore
overstates what switching to bytecode alone would buy.

Cleanly separating (a) from (b) requires a third implementation that varies one
factor at a time — a tree-walk interpreter in C++, or a bytecode VM in Python.
Neither exists here, so the split is **not** something this benchmark can
deliver, and the numbers above are bounds and attributions, not a decomposition.

## Reproducing

```bash
python3 benchmarks/run_benchmarks.py --runs 9 --warmup 2
```

This configures and builds `cpp/build-release` in `Release` mode, verifies
dialect output equality, runs everything, and writes
[`results/raw_timings.json`](results/raw_timings.json) (every individual sample,
plus the captured environment) and
[`results/raw_timings.csv`](results/raw_timings.csv).

Then, for the analysis in
[Trying to isolate the two effects](#trying-to-isolate-the-two-effects):

```bash
python3 benchmarks/isolate_overhead.py --repeat 7
```

Use `--skip-build` on the first script to reuse an existing `cpp/build-release`.

## Limitations

- **The headline ratio conflates two effects** and cannot be decomposed here.
  This is the single most important caveat; see above.
- **Three microbenchmarks, one language subset.** No strings, arrays, objects,
  or mutual recursion — the intersection of what both runtimes support. Results
  do not generalise to a fuller language.
- **One machine, one configuration.** Apple M3, macOS, Apple clang, CPython
  3.12.4 from Anaconda. A different CPython build, an x86 host, or GCC/libstdc++
  could move these numbers substantially. Nothing here is cross-platform.
- **No CPU pinning, no thermal control, no interference isolation.** Run-to-run
  spread is mostly under 5 %, but the C++ `fib` samples spanned 23 %
  max-to-min (0.0808–0.0993 s — an 18 ms outlier on a ~81 ms workload), which is
  why medians and full ranges are reported and all 72 raw samples are retained.
  Re-running the whole suite from a clean build moved the three headline ratios
  by under 1× (28.4/20.9/27.6 → 27.9/21.6/27.5), so treat the reported figures
  as good to roughly ±5 %, not to the quoted decimal places.
- **Process-level timing.** Each sample includes fork/exec and dynamic linking.
  This is deliberate — it is the real cost of running a source file — but it
  means the C++ numbers carry a ~2 ms floor that is not VM work. The
  startup-adjusted table corrects for this by subtraction, which assumes fixed
  cost is additive and independent of workload.
- **Startup subtraction is approximate.** The near-empty program still lexes,
  parses, compiles and executes one statement, so it slightly overstates pure
  fixed cost.
- **AST node counts at full scale are extrapolated**, not measured directly:
  profiling runs at 1/10 size (`loop`, `closure`) or `fib(21)` to keep cProfile
  overhead tolerable. The loop scalings are exact; the `fib` scaling
  (635621/35421) is approximate because the leaf-to-internal call mix shifts
  slightly with `n`.
- **cProfile perturbs what it measures.** The 33 %–53 % dispatch fractions come
  from an instrumented run and are indicative, not exact; per-call profiling
  overhead inflates the apparent share of frequently-called small functions,
  which is precisely what `visit` is.
- **Bytecode instructions per iteration were counted from a static
  disassembly** of the top-level chunk. The VM has no instruction counter, and
  the disassembler does not descend into nested function chunks, so the
  ~8.4 ns/instruction figure is available only for `loop`.
- **`print` formatting differs between the runtimes** at the display layer: the
  VM's `std::to_chars` shortest-round-trip formatting renders `600000` as
  `6e+05`, while Python prints `600000`. The benchmarks therefore print only the
  accumulator (which encodes the full iteration count) and not the loop counter.
  This is a display difference, not a value difference — the underlying
  arithmetic agrees exactly.
