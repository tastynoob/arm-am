# frontend_test

Frontend microbenchmarks ported from
[OpenXiangShan/nexus-am tests/frontendtest](https://github.com/OpenXiangShan/nexus-am/tree/master/tests/frontendtest)
(the top-level `tests/*.c` set).  Each test is one `.bin`.

## Groups

- Fetch/direction: `2fetch`, `brsimple`, `brnum`, `brnum2`, `brnum2_uftb`,
  `brnum3`, `brwidth`, `resolve`.
- History predictors: `tage1`, `tage2`, `tage3`, `tage4`, `tage5`, `ittage`.
- Return-address stack: `rastest`, `ras_recursive`.
- Width (non-branch reference): `aluwidth`, `fpuwidth`, `renamewidth`,
  `ifuwidth`, `forloop`.
- `fe_fb_supply` holds two taken branches per pair and varies the number of
  aligned 32 B fetch groups covering their correct path.
- `fe_indirect_jump` isolates one AArch64 `br` site with fixed, cyclic and
  shuffled targets.

`fetchfrag` is not ported: it depends on RISC-V compressed (`c.add`)
instructions to create fetch fragmentation inside 32 B, and AArch64 has
fixed-width 4 B instructions, so there is no equivalent test.

## AArch64 port notes

- RISC-V `beqz`/`bnez`/`blt`/`bne`/`j` became `cbz`/`cbnz`/`cmp`+`b.cond`/`b`.
- `jal`/`ret` became `bl`/`ret`; `fadd.d` became `fadd dN, ...`.
- `brnum3`'s `lui` padding is now `nop`; it is still 4 B and keeps the
  multi-branch block longer than 32 B.
- `2fetch` uses 64 B alignment and two three-instruction blocks inside one
  line.
- `ittage`'s indirect call is a C call through a `volatile` function pointer,
  which lowers to `blr`; `tage5`/`ittage` use `cbnz` for the forced branch.
- The ported tests use `BENCH_RUN(name, expr)` from `am/include/bench.h`; it emits
  `BENCH_FORMAT test=frontend_test/<test> ipc=... cycles=... instret=...
  status=PASS`.  These tests measure timing, not architectural correctness, so
  `status=PASS` only means the image ran to completion.  QEMU cycle counts are not meaningful; use gem5/RTL for timing.

```sh
make APP=frontend_test run
make APP=frontend_test TEST=2fetch run
make APP=frontend_test TEST=brsimple gem5-run
```

Images: `build/arm64-minivirt/frontend_test/<name>.bin`.

## 32 B fetch groups with 2taken and 2fetch

Run the same `fe_fb_supply.bin` on the two machines. On gem5 keep
`maxTakenPredsPerCycle=2` and `enableIdealTwoFetch=true`. The baseline uses a
logical prediction window of up to 64 B per stream. On the RTL of interest,
the peak is four 32 B prediction blocks per cycle. The test varies the number
of aligned 32 B **correct-path** groups needed for the same dynamic work.

```sh
make APP=frontend_test TEST=fe_fb_supply gem5-run
```

Each lap visits 16 pairs of direct-jump streams, A → B → next A. The short
streams all execute `add; fadd; b` on invariant register inputs. A pair thus
carries six instructions (24 useful bytes) and two taken branches. Two streams
per cycle can supply roughly six instructions per cycle, below this gem5
configuration's eight-wide commit ceiling. Slot bases are 192 B apart. All
phases use the same slot stride and branch order, and each stream stays in
one 64 B cache line. Prior to timing, each phase runs its own kernel for 64 laps.

| Phase | Entry offsets of A, B within their respective lines | 32 B groups per pair | Useful bytes per pair |
| --- | --- | ---: | ---: |
| `g11` | +20, +20 | 1 + 1 = 2 | 24 |
| `g12` | +20, +24 | 1 + 2 = 3 | 24 |
| `g21` | +24, +20 | 2 + 1 = 3 | 24 |
| `g22` | +24, +24 | 2 + 2 = 4 | 24 |
| `fit16` | +16, +16 | 1 + 1 = 2 | 24 |
| `full64` | +0, +0, both streams 16 instructions long | 2 + 2 = 4 | 128 |

At +20 the branch is at +28. At +24 it moves to +32, the first instruction
of the second group. The short streams have identical instruction mixes.
`fit16` controls for a 4 B shift that stays inside the first group.
`full64` is a separate full-window reference. The software pair specifies
adjacent dynamic streams. Hardware decides whether to publish A and B
together and which stream occupies the second prediction slot.

Use the raw `instret / cycles` and compare `cycles_g22 / cycles_g11` at equal
iteration counts within each machine. Check the two mixed cases and `fit16`
before attributing a difference to group handling. PCs and predictor indexing
also change. To reduce fixed timing overhead, run again at `ITERS=2048` in a
separate `BUILD_DIR` and compare extra cycles per extra pair. Check both machines
on the same binary for each iteration count.

In the local ideal ARM baseline with difftest, `g11` took 16,989 cycles at
1,024 laps; `g12`, `g21`, `g22` and `fit16` each took 16,975. All five
retired 100,380 instructions. Doubling the lap count added exactly 16,896
cycles for 16,384 extra pairs in every short phase (1.03125 cycles/pair).
This is the baseline for checking for an additional RTL boundary cost.

Each UART record includes `pairs`, `path_fb32` and `path_bytes` for the timed
A/B bodies. Divide by measured cycles for pairs, correct-path group equivalents
and useful instruction bytes per cycle. These static numerators exclude loop
control, entry, padding and speculation. They quantify the work sustained
by the full core. To measure physical publication or consumption, accumulate
a histogram of accepted valid groups (0–4, including idle cycles) and, if
available, their valid byte counts in the same window. Sample IFU consumption
first, then BPU publication or redirects to localize a gap. Confirm RTL slot
semantics if some slots carry candidates. The 64 B baseline's FTQ stream
counts have different units. In particular, a four-group `full64` pair
contains 128 useful bytes; commit IPC alone cannot verify same-cycle delivery.

For a PMU-less RTL use the matching ELF. Time from the **second** committed
`fe_fb_<phase>_begin` to the following committed `fe_fb_<phase>_end`.
The interval includes the entry branch and excludes the return. Divide
`roi_insts` by this cycle difference and use the same markers on gem5 when
comparing exact windows. With `N=ITERS`, `roi_insts` is `1+98*N` for the
short cases and `1+514*N` for `full64`. The UART reports the same geometry
with `status=NO_PMU` when either PMU counter is unavailable.

## Indirect jump target prediction

中文案例从目标表和汇编出发，说明如何选择预热轮数、解读 IPC 并与 RTL 对齐。[fe_indirect_jump 案例分享](fe_indirect_jump/CASE_STUDY.md)

`fe_indirect_jump` runs one static `br x9` in a hot loop. It reads a byte
from the same 1 KiB circular array on every jump. The byte chooses a
16-byte target slot. All four slots share a single aligned 64 B line.
Each executes two adds to update a digest with its own tag, then a direct
`b` to the common loop tail. The conditional `b.ne` at that tail is taken
on every jump except the last. Wrapping the array index uses a bit mask.
Calls, returns, table generation and reference checking are outside the
marked window.

| Phase | Target order for a 1,024-jump lap |
| --- | --- |
| `fixed` | Always target 0 |
| `cycle4` | Targets 0, 1, 2, 3 in rotation, 256 visits each |
| `shuffle4` | A fixed-seed shuffle of the same 256 copies of each target, replayed every lap |

For the primary comparison use `cycle4` and `shuffle4`. Only the target
order changes. Each runs the identical dispatch PC, target slots, conditional
branch direction sequence and data address sequence. The checksum checks
which targets actually executed and in which order. Compute cycles/jump as
`cycles / jumps`. It measures end-to-end throughput; use per-PC mispredicts
to distinguish the indirect predictor from the loop branch.

```sh
make APP=frontend_test TEST=fe_indirect_jump gem5-run
```

By default one image runs all three phases and prints three records. Each
warms for two laps, then times `ITERS` laps (default 32, or 32,768 timed
indirect jumps). For separate gem5 per-PC reports, select `INDIRECT_PATTERN`
and keep each output directory. For example:

```sh
for p in fixed cycle4 shuffle4; do
    make APP=frontend_test TEST=fe_indirect_jump INDIRECT_PATTERN="$p" \
        BUILD_DIR="build/fe-indirect/$p/bin" GEM5_OUTDIR="build/fe-indirect/$p/gem5" gem5-run
done
```

Read `fe_ij_branch` and `fe_ij_loop_branch` from the matching ELF with
`aarch64-none-elf-nm -n`; look up the two PCs in `topMispredictsByBranch.csv`.
In a default-length **single-phase** run each PC executes 34,816 times
including warm-up. `tgtMiss`, `dirMiss` and `noPredMiss` are separate columns.
Keep these counts paired with the CSV's `total`. The all-phase CSV aggregates
the three patterns at the same PCs.

In the recorded pre-merge run at `0x40000000` (2taken and ideal 2fetch), the single-phase
`cycle4` and `shuffle4` runs took 3.004 and 15.007 cycles per timed jump.
At the `br` PC the whole-run `tgtMiss` counts were 7 and 26,539 out of
34,816 each. At the loop `b.ne` PC both runs had four direction misses.

On RTL use the same binary and the UART PMU results. With only commit PCs and
cycles, use the second committed `fe_ij_begin` and the following `fe_ij_end`
for a single phase. In the three-phase image, use begin/end pairs 2, 4 and 6.
The entry branch is included, the end marker is excluded. The exact window
retires `1 + 10 * jumps` instructions. The UART PMU window includes a small
fixed measurement overhead. Without PMU support the kernel still runs and
checks its digest.
