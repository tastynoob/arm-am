# fp_chain

Floating-point FMA dependence-chain tests.  Every test is one `.bin` with one
timed outer loop; the loop body is a pure register chain with no load, store
or inner branch.  `acc_chain` is the accumulation-chain case and the primary
test; the other three isolate the remaining FMA input paths and a
no-dependence throughput control.

The operand setup is shared: `v0..v23 = 8.0`, `v24 = 8.0`, `v25 = 2.0`,
`v26 = -2.0`.  Every product is a power of two and every update is exact, so
all values stay in `{8.0, -8.0}`.  There is no overflow, NaN or denormal, so
the measured time is the FMA dependency latency rather than an exception or
subnormal penalty.

| Test | Loop-carried result feeds | FMA chain | FMAs / iteration | Body insns |
| --- | --- | --- | ---: | ---: |
| `acc_chain` | accumulator `Vd` | 256 | 256 | 258 |
| `mul1_chain` | multiplicand `Vn` | 16 x 16 = 256 | 256 | 258 |
| `mul2_chain` | multiplicand `Vm` | 16 x 2 = 32 | 32 | 34 |
| `indep16` | none (independent) | - | 32 | 34 |

`acc_chain` alternates `v24*v26` and `v24*v25` into `v0`; each pair adds
`-16.0 + 16.0 = 0`, so the accumulator stays at `8.0`.  `mul1_chain` and
`mul2_chain` feed the previous result into the first and the second
multiplicand respectively, which exercises a different producer-consumer
bypass path.  `indep16` has no loop-carried dependence (its two 16-FMA groups
are WAW pairs removed by renaming) and is the throughput control.

`BENCH_FORMAT` reports IPC for the whole timed call, including the one-time
operand setup.  The per-FMA metric is

```text
cycles/FMA = (cycles / ITERS) / FMAs_per_iteration
```

`ITERS` (default 1000) is the outer-loop trip count; `ITERS=64` matches the
original case's trip count.  One thousand iterations give 256K dependent FMAs
for the 256-FMA bodies.  `mul2_chain` and `indep16` have only 32 FMAs per
iteration, so loop overhead is a larger fraction of their IPC; normalize per
FMA when comparing them.

On the current KMHv3 gem5 model the vector FMA latency is one cycle, so
`acc_chain` and `mul1_chain` report IPC 1.00 while the `indep16` control
reaches about 4 FMA/cycle.  The dependent tests are still serialized; the
absolute cycles/FMA is a property of the target core.

```sh
make APP=fp_chain TEST=acc_chain run
make APP=fp_chain run
make APP=fp_chain TEST=acc_chain gem5-run
```

Images: `build/arm64-minivirt/fp_chain/<test>.bin`.
