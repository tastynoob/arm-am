# mix_width

Mixed-instruction throughput for the rename -> IQ dispatch path.  The body of
each test is a **fixed-seed pseudorandom permutation** of its instruction
classes, not blocks of one class and not a round-robin.  The order is
deterministic for reproducibility, but irregular enough to avoid obvious
8-ALU / 8-load patterns.

All body instructions are independent:

- ALU/FP/MUL destinations are only written, never read by another body op.
- Loads and stores use disjoint 4 KiB regions; no load-use or store-load pairs.
- Sources are constants; only WAW name dependences remain, which renaming
  removes.
- A mixed branch is a **not-taken** `cbz x0, 9f` (x0 is constant 1, target at
  the end of the body), so it does not perturb branch prediction or fetch.

| Test | Instruction mix | Body ops |
| --- | --- | ---: |
| `alu_fp` | 32 add + 32 fadd | 64 |
| `alu_ld` | 32 add + 32 ldr | 64 |
| `alu_st` | 32 add + 32 str | 64 |
| `alu_mul` | 32 add + 32 mul | 64 |
| `alu_fp_ld_st` | 16 each add/fadd/ldr/str | 64 |
| `alu_branch_ld_st` | 16 each add/cbz/ldr/str | 64 |
| `alu_fp_branch_ld_st` | 8 each add/fadd/cbz/ldr/str | 40 |
| `alu_mul_branch_ld_st` | 8 each add/mul/cbz/ldr/str | 40 |
| `all_types` | 8 each add/fadd/mul/cbz/ldr/str | 48 |

`ops/cyc` is body instructions per cycle; loop-control overhead is included in
`ipc` but not in `ops`.

```sh
make APP=mix_width run
make APP=mix_width TEST=alu_branch_ld_st gem5-run
```

Images: `build/arm64-minivirt/mix_width/<test>.bin`.
