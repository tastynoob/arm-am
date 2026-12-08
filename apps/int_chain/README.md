# int_chain

Integer dependence-chain tests.  Every test in this set has a true data
dependency; fully independent bodies belong in `throughput`.

| Test | Body | Ops / iteration | Key metric |
| --- | --- | ---: | --- |
| `madd_chain` | 256 dependent 64-bit MADD | 256 | cycles/MADD |
| `madd_mul` | 4 MADD + 8 MUL per 12-op block | 1536 | multiply ops/cycle |

`ITERS` (default 1000) is the outer-loop trip count; the original cases used
64.

## madd_chain

`madd x0, x24, x26, x0` and `madd x0, x24, x25, x0` alternate 128 times, so
the loop body is one chain of 256 dependent MADD instructions.  The setup is
`x0 = 8`, `x24 = 8`, `x25 = 2`, `x26 = -2`: the two products are -16 and +16,
so a pair adds exactly zero and x0 alternates between -8 and 8.  The chain
never overflows.

`cycles/MADD = (cycles / ITERS) / 256`.

## madd_mul

Each 12-instruction block has 4 MADD and 8 MUL; 128 blocks make a
1536-instruction body.  `x30 = 1` and `x29 = 2` are the constant multipliers,
and `x0..x7`, `x16..x19` are the destinations.  The MADD accumulators are
x0, x3, x6 and x17: each is a true dependency, revisited every 12
instructions, so the MADD latency is hidden while the mix measures multiplier
throughput.  The MUL destinations are overwritten once per block, creating
renamed WAW only.  x30 is also the link register; it is in the clobber list
and the compiler saves/restores it around the function.

`cycles/op = cycles / (ITERS * 1536)`.

```sh
make APP=int_chain TEST=madd_chain run
make APP=int_chain TEST=madd_mul run
make APP=int_chain run
```

Images: `build/arm64-minivirt/int_chain/<test>.bin`.
