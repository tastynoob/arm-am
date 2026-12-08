# postindex

Post-index vs explicit-address load throughput.  The post-index form updates
the cursor as part of the load; the explicit form uses a separate ADD.  The
set also varies the number of streams (one or four), the load form (LDR or
LDP), and finally runs the combined body used by the original case.

All tests read the 8 KiB `bench_buffer`, warmed before timing.  The
four-stream bodies use four cursors at 512-byte spacing, so the streams are
independent; the single-stream bodies use one cursor and therefore carry a
serial address-generation chain.

| Test | Load form | Post-index | Streams | Loads / iteration | Body insns |
| --- | --- | --- | ---: | ---: | ---: |
| `post1` | LDR | yes | 1 | 32 | 35 |
| `explicit1` | LDR | no (+32 ADD) | 1 | 32 | 67 |
| `post4` | LDR | yes | 4 | 32 | 38 |
| `explicit4` | LDR | no (+32 ADD) | 4 | 32 | 70 |
| `ldp_post4` | LDP | yes | 4 | 32 | 38 |
| `postindex_split` | LDR + LDP | yes | 4 | 64 | 74 |

`Body insns` counts the in-loop cursor setup, the loads/ADDs, and
`subs`/`b.ne`.

`post1` and `explicit1` execute the same 32 loads at the same addresses; the
explicit form adds 32 separate ADD instructions, so compare cycles per load,
not IPC.  `post4` and `explicit4` make the same comparison with four
independent cursors, which removes the single-stream serialization.

Each LDP reads 16 bytes (two words) but the post-index advances its cursor by
only 8 bytes, so consecutive pairs overlap by one word.  This is the original
case's addressing, not a straight 16-byte stride.  `postindex_split` runs the
four-stream LDR body, resets the cursors, then runs the four-stream LDP body;
the cursor resets are part of the measured loop.

`ITERS` (default 100000) is the outer-loop trip count; the original case used
1024.  The per-load metric is

```text
cycles/load = cycles / (ITERS * loads_per_iteration)
```

`BENCH_FORMAT` reports IPC for the whole timed call, including the in-loop
cursor setup.

```sh
make APP=postindex TEST=postindex_split run
make APP=postindex run
make APP=postindex TEST=post4 gem5-run
```

Images: `build/arm64-minivirt/postindex/<test>.bin`.
