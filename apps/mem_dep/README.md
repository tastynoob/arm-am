# mem_dep

Single-core memory-dependence violation tests.  These exercise the out-of-order
load/store path and the memory-dependence predictor (MDP); they are not
exceptions, page faults, or multi-core litmus tests.

The tests execute the hazard patterns; no software correctness check is added.  A
correct core recovers by flushing/replaying, so the interesting signal is the
gem5 MDP counter, not a software PASS/FAIL:

- RAW: an older store followed by a younger load from the same address/line.
- WAR: an older load followed by a younger store to the same address/line.
- Loop-carried RAW: the load in iteration `i+1` depends on the store from
  iteration `i`; this is what makes the MDP work across loop iterations.

| Test | Pattern | Expected gem5 MDP behaviour |
| --- | --- | --- |
| `raw_same_addr` | store then load, same address | easy; only cold/warm-up violations |
| `raw_store_pair` | two stores then load, same address | easy; only cold/warm-up violations |
| `raw_loop_carry` | store at `i`, two loads at `i+1` | **hard/intentional**: sustained predicted violations |
| `raw_loop_late` | loop-carried RAW with a delayed store address | predictor still handles it; low violations |
| `raw_train_flip` | train dependent/independent store-load pairs, then flip | training test; low violations |
| `war_same_addr` | load then store, same address | easy; low violations |
| `war_same_line` | load word 0, store word 1 of the same line | easy; low violations |
| `mixed` | random mix of the above | low violations, branch noise |

The relevant gem5 counters are under `system.cpu.MemDepUnit__0`:
`conflictingLoads`, `mdpUnpredictedViolations`, `mdpPredictedViolations`,
`phastViolationUpdates`, and `mdpFalseDepAtCommit`.  The canonical line uses
`status=DONE`; it only means the workload completed, while the counters show
whether the hazard was actually exercised.  There is intentionally no
error-checking code in the tests.

```sh
make APP=mem_dep run
make APP=mem_dep TEST=raw_loop_carry gem5-run
```

Images: `build/arm64-minivirt/mem_dep/<test>.bin`.
