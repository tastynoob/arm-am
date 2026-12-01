#include <bench.h>
#include "layout.h"

#ifndef TEST_ITERS
#define TEST_ITERS 1024
#endif

/* full64 executes 16 instructions per stream, plus subs/b.ne per lap. */
_Static_assert(TEST_ITERS > 0 &&
               TEST_ITERS <= (UINT32_MAX - 1024) / (2 * 16 * FB_PAIRS_PER_LAP + 2),
               "ITERS must be positive and fit the 32-bit PMU instruction window");

#define DECLARE(name, a, b, insns) void fe_fb_##name(uint64_t laps);
FB_LAYOUTS(DECLARE)
#undef DECLARE

struct layout {
    const char *name;
    void (*kernel)(uint64_t);
    unsigned a, b, insns;
};

#define ENTRY(name, a, b, insns) { #name, fe_fb_##name, a, b, insns },
static const struct layout layouts[] = { FB_LAYOUTS(ENTRY) };
#undef ENTRY

static unsigned groups32(unsigned offset, unsigned bytes)
{
    return 1 + (offset + bytes - 1) / 32 - offset / 32;
}

static int run_phase(const struct layout *layout, int have_pmu)
{
    const unsigned long long pairs = (unsigned long long)TEST_ITERS * FB_PAIRS_PER_LAP;
    const unsigned bytes = layout->insns * 4;
    const unsigned groups = groups32(layout->a, bytes) + groups32(layout->b, bytes);
    const unsigned long long roi_insts = 1 + 2 * pairs * layout->insns + 2ULL * TEST_ITERS;

    layout->kernel(64);
    if (!have_pmu) {
        layout->kernel(TEST_ITERS);
        printf("fe_fb_supply phase=%s pairs=%llu path_fb32=%llu path_bytes=%llu "
               "roi_insts=%llu status=NO_PMU\n", layout->name, pairs, pairs * groups,
               pairs * 2 * bytes, roi_insts);
        return 0;
    }

    bench_fence();
    uint64_t start_cycles = am_read_cycles();
    uint32_t start_insts = am_read_instret();
    layout->kernel(TEST_ITERS);
    uint64_t cycles = am_read_cycles() - start_cycles;
    uint32_t instret = (uint32_t)am_read_instret() - start_insts;
    int valid = cycles > 0 && instret >= roi_insts;

    bench_format(cycles, instret, "phase=%s iters=%llu pairs=%llu path_fb32=%llu "
                 "path_bytes=%llu roi_insts=%llu cycles=%llu instret=%u status=%s",
                 layout->name, (unsigned long long)TEST_ITERS, pairs, pairs * groups,
                 pairs * 2 * bytes, roi_insts, (unsigned long long)cycles, (unsigned)instret,
                 valid ? "PASS" : "BAD_COUNTERS");
    return !valid;
}

int main(void)
{
    bench_banner_plain("fe_fb_supply");
    int have_pmu = am_pmu_available() && am_instret_available();
    int status = 0;
    for (size_t i = 0; i < sizeof(layouts) / sizeof(layouts[0]); ++i) {
        status |= run_phase(&layouts[i], have_pmu);
    }
    return status;
}
