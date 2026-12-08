# arm-am

AArch64 bare-metal AM runtime and small tests for QEMU `mini-virt`
(`-M mini-virt,platform=bm`, console UART at `0x13000000`).

## Apps

| App | What it does |
| --- | --- |
| `hello` | Prints a fixed hello message; smoke test for console output and exit |
| `basic` | Integer loop and small-buffer memory loop with cycle counts |
| `packedtest` | 32-bit register-file pressure with a streaming load and 24-register blocks |
| `move_elim` | Move-elimination check with a streaming load and unrolled register moves |
| `throughput` | Instruction-throughput test set (ALU, chained ALU, cmp+branch, scalar/pair L1 load/store); one `.bin` per test, shared build rules and README (`throughput/README.md`) |
| `mix_width` | Mixed-instruction rename/dispatch throughput with independent interleaved ALU/FP/load/store/branch/mul bodies |
| `fp_chain` | FMA dependence chains: accumulator, both multiplicand paths, and an independent-FMA throughput control |
| `fp_mix` | Vector FP class throughput: FADD/FMUL/FMLA alone and in regular pair/triple mixes |
| `int_chain` | Integer dependence chains: 64-bit MADD chain and MADD/MUL mix |
| `stream_ld` | Streaming load bandwidth over a configurable footprint and pass count |
| `chain_ld` | Pointer-chasing memory latency over a configurable footprint |
| `ld_use_st` | Same-line load-use-store RMW chain |
| `postindex` | Post-index vs explicit-address load throughput (1/4 streams, LDR/LDP) |
| `mem_test_latency` | Pointer-chasing memory latency test with cache-flush footprint |
| `mem_test_bw` | Strided/unrolled memory bandwidth test (`mem` or `cache`) |
| `frontend_test` | Frontend fetch/branch/history/RAS/width tests ported from OpenXiangShan nexus-am `tests/frontendtest` |
| `br_target_test` | Call, indirect, jump and return branch-target tests |
| `cond_br_test` | Conditional-branch direction patterns |
| `mem_dep` | Single-core RAW/WAR memory-dependence violation tests |
| `mdp_bench` | Teaching MDP microbenchmarks (N2 LPT vs gem5 PHAST/StoreSet) |

An app is a test set.  Every test is one minibench and produces one `.bin`;
`TEST=<name>` selects a test in any set.  `basic` is simply the app with the
integer/memory smoke loops, not the name of the collection.  A one-test app such as `hello` is simply a test set
with one test (named after the app); it follows exactly the same build rule as
`throughput`.  All `.bin`s of a set are written directly into its build directory,
e.g. `build/arm64-minivirt/throughput/alu.bin`.  Each test set has one
`README.md`; its test list, source layout and parameters live in
`apps/<app>/app.mk`.

## Build and run

```sh
cp config.local.mk.example config.local.mk   # adjust QEMU/toolchain paths
make list
make APP=hello run
make APP=mem_test_latency run
make APP=mem_test_bw TEST_TYPE=mem run
make APP=throughput run      # all instruction-throughput tests
make APP=throughput TEST=alu run   # one throughput test
make APP=mix_width run
make APP=stream_ld FOOTPRINT=64M PASSES=2 run
make APP=stream_ld FOOTPRINT=64M PASSES=2 gem5-run
make APP=frontend_test run
make APP=frontend_test TEST=2fetch gem5-run
make APP=cond_br_test run
make APP=mem_dep run
make cputest
```


## Machine-readable results

Every performance test with a timed core loop emits one canonical line:

```text
BENCH_FORMAT test=<app>/<test> ipc=<x.xx> [field ...]
```

`test` and `ipc` are mandatory.  Everything after them is caller-defined,
formatted with printf-style arguments.  When there are multiple results, use a
semantic field rather than an index: `loop=integer`, `phase=pass0`,
`phase=total`, `cache=L2 stride=64 footprint=2048`, etc.

Throughput/bandwidth are not baked into the formatter.  Tests that need them
either add explicit extra fields or print a separate human-readable log;
bandwidth/latency lines remain friendly output, while scripts use
`BENCH_FORMAT` for the normalized IPC result.  Correctness-only suites such as
`cputest` do not emit it.

Extract records from one or more logs (or stdin) with:

```sh
scripts/bench_extract.py build/gem5-data/throughput/alu/run.log
scripts/bench_extract.py build/gem5-data/*/*/run.log -o results.tsv
scripts/bench_extract.py build/gem5-data/*/*/run.log --json -o results.json
```

The TSV header is the union of `test`, `ipc` and all caller-defined fields;
missing fields are left blank.  `test` and `ipc` are validated, and malformed
records make the tool exit non-zero.  Values are whitespace-delimited
`key=value` tokens, so field values cannot contain spaces.

QEMU `mini-virt` accepts the raw `.bin` image produced by `make`, not the ELF.
`make run` already passes the `.bin`.  The gem5 `--bare-metal` path in the
current KMHv3 tree also consumes the raw `.bin` (`--generic-arm-cpt
--raw-cpt`); `make APP=... gem5-run` handles that.

When adding a test, run it on gem5 as well:
`make APP=<app> TEST=<test> gem5-run`.  QEMU is for functional smoke tests;
its cycle counts are not meaningful for microarchitecture measurements.
