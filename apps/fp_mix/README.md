# fp_mix

Vector FP class throughput.  Each test is one `.bin` with one timed outer
loop; the body is a regular sequence of FADD/FMUL/FMLA instructions with
constant sources.  The seven tests separate the three classes, the three
pairs and the three-class mix, so a port or issue-width limit shows up as a
drop in ops/cycle when a class is added.

`v30 = 1.0` and `v31 = 0.5` are the constant sources; `v0..v7` and
`v16..v19` are the 12 destinations.  They are cleared once before the loop so
the FMLA accumulators start at zero.  FADD and FMUL only write their
destination.  FMLA reads its destination as the accumulator, so each FMLA
destination is revisited every 12 instructions: that spacing usually hides a
typical FMA latency, but the FMLA bodies are not dependency-free.  `add_mul`
is the pair with no true dependencies.

| Test | Classes per 12-op block | Ops / iteration | Body insns |
| --- | --- | ---: | ---: |
| `fadd` | 12 FADD | 48 | 50 |
| `fmul` | 12 FMUL | 48 | 50 |
| `fmla` | 12 FMLA | 48 | 50 |
| `add_mul` | 6 FADD + 6 FMUL | 48 | 50 |
| `fmla_add` | 6 FMLA + 6 FADD | 48 | 50 |
| `fmla_mul` | 6 FMLA + 6 FMUL | 48 | 50 |
| `fmla_add_mul` | 4 FMLA + 4 FADD + 4 FMUL | 1536 | 1538 |

The first six tests repeat the 12-op block four times (48 ops).  The
`fmla_add_mul` body keeps the original 128 repetitions (1536 ops), so it is
long enough to amortize loop control but still fits comfortably in L1I.

`ITERS` (default 100000) is the trip count for the 48-op bodies;
`BIG_ITERS` (default 2000) is the trip count for `fmla_add_mul`.  The two
defaults give 4.8M and 3.1M body ops respectively, so neither timed region is
dominated by loop control.  `ITERS=64 BIG_ITERS=64` matches the original trip
count (64).

`BENCH_FORMAT` reports IPC for the whole timed call, including the one-time
operand setup.  ops/cycle is the body op count divided by the cycles; loop
control is included in IPC but not in the op count.

## KMHv3 gem5 data

At the defaults above, on the current model:

| Test | cycles | instret | IPC |
| --- | ---: | ---: | ---: |
| `fadd` | 1,200,423 | 5,000,042 | 4.16 |
| `fmul` | 1,200,423 | 5,000,042 | 4.16 |
| `fmla` | 1,200,423 | 5,000,042 | 4.16 |
| `add_mul` | 1,200,432 | 5,000,042 | 4.16 |
| `fmla_add` | 1,200,432 | 5,000,042 | 4.16 |
| `fmla_mul` | 1,200,432 | 5,000,042 | 4.16 |
| `fmla_add_mul` | 775,520 | 3,076,041 | 3.96 |

All three classes share one SIMD pipeline in this model, so the seven tests
are flat at about 4 FP ops/cycle.  A target with separate FADD/FMUL/FMA pipes
is where the pair and triple mixes can differ.

```sh
make APP=fp_mix TEST=fmla_add_mul run
make APP=fp_mix run
make APP=fp_mix TEST=fadd gem5-run
```

Images: `build/arm64-minivirt/fp_mix/<test>.bin`.
