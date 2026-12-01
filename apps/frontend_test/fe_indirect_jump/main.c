#include <bench.h>
#include "jump.h"

#ifndef TEST_ITERS
#define TEST_ITERS 32
#endif
_Static_assert(TEST_ITERS > 0 &&
               TEST_ITERS <= (UINT32_MAX - 1024) / (JUMP_PERIOD * INSNS_PER_JUMP),
               "ITERS must be positive and fit the 32-bit instruction counter");

enum pattern { pattern_all, pattern_fixed, pattern_cycle4, pattern_shuffle4 };
#ifndef INDIRECT_PATTERN
#define INDIRECT_PATTERN pattern_all
#endif
/* Selecting a phase for per-PC simulator statistics changes only image data. */
static const volatile enum pattern selected = INDIRECT_PATTERN;
static const char *const names[] = {"all", "fixed", "cycle4", "shuffle4"};
static uint8_t targets[JUMP_PERIOD] __attribute__((aligned(64)));
uint32_t fe_ij_run(uint64_t jumps, const uint8_t *sequence);

static void prepare(enum pattern p)
{
    for (unsigned i = 0; i < JUMP_PERIOD; ++i) {
        targets[i] = p == pattern_fixed ? 0 : i % 4;
    }
    if (p == pattern_shuffle4) {
        uint32_t state = 0x291ac2e5;
        for (unsigned i = JUMP_PERIOD - 1; i > 0; --i) {
            state = state * 1664525u + 1013904223u;
            unsigned j = ((uint64_t)state * (i + 1)) >> 32;
            uint8_t tmp = targets[i];
            targets[i] = targets[j];
            targets[j] = tmp;
        }
    }
}

static uint32_t expected_digest(void)
{
    uint32_t digest = JUMP_SEED;
    for (unsigned lap = 0; lap < TEST_ITERS; ++lap) {
        for (unsigned i = 0; i < JUMP_PERIOD; ++i) {
            digest = digest * 33u + targets[i] + 1u;
        }
    }
    return digest;
}

static int run_phase(enum pattern p, int have_pmu)
{
    const unsigned long long jumps = (unsigned long long)TEST_ITERS * JUMP_PERIOD;
    const unsigned long long roi_insts = 1 + INSNS_PER_JUMP * jumps;
    prepare(p);
    uint32_t expected = expected_digest();
    fe_ij_run(2 * JUMP_PERIOD, targets);

    uint64_t start_cycles = 0;
    uint32_t start_insts = 0;
    if (have_pmu) {
        bench_fence();
        start_cycles = am_read_cycles();
        start_insts = am_read_instret();
    }
    uint32_t digest = fe_ij_run(jumps, targets);
    if (!have_pmu) {
        printf("fe_indirect_jump phase=%s jumps=%llu roi_insts=%llu digest=%08x "
               "expected=%08x status=%s\n", names[p], jumps, roi_insts, digest,
               expected, digest == expected ? "NO_PMU" : "BAD_DIGEST");
        return digest != expected;
    }
    uint64_t cycles = am_read_cycles() - start_cycles;
    uint32_t instret = (uint32_t)am_read_instret() - start_insts;
    int valid_counts = cycles > 0 && instret >= roi_insts;
    const char *status = valid_counts ? "PASS" : "BAD_COUNTERS";
    if (digest != expected) {
        status = "BAD_DIGEST";
    }
    bench_format(cycles, instret, "phase=%s jumps=%llu roi_insts=%llu digest=%08x "
                 "expected=%08x cycles=%llu instret=%u status=%s", names[p],
                 jumps, roi_insts, digest, expected, (unsigned long long)cycles,
                 (unsigned)instret, status);
    return !valid_counts || digest != expected;
}

int main(void)
{
    bench_banner_plain("fe_indirect_jump");
    int have_pmu = am_pmu_available() && am_instret_available();
    int status = 0;
    for (enum pattern p = pattern_fixed; p <= pattern_shuffle4; ++p) {
        if (selected == pattern_all || selected == p) {
            status |= run_phase(p, have_pmu);
        }
    }
    return status;
}
