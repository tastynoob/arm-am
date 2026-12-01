/*
 * Independent-FMA throughput control.
 *
 * There is no loop-carried dependence: the body issues two groups of 16 FMLAs
 * to the same 16 destinations, so the WAW pairs are removed by renaming and
 * the test measures FMA issue throughput rather than latency.
 */
#include "common.h"

#define INDEP16_BODY \
    "fmla v0.4s, v24.4s, v26.4s\n\t" \
    "fmla v1.4s, v24.4s, v26.4s\n\t" \
    "fmla v2.4s, v24.4s, v26.4s\n\t" \
    "fmla v3.4s, v24.4s, v26.4s\n\t" \
    "fmla v4.4s, v24.4s, v26.4s\n\t" \
    "fmla v5.4s, v24.4s, v26.4s\n\t" \
    "fmla v6.4s, v24.4s, v26.4s\n\t" \
    "fmla v7.4s, v24.4s, v26.4s\n\t" \
    "fmla v16.4s, v24.4s, v26.4s\n\t" \
    "fmla v17.4s, v24.4s, v26.4s\n\t" \
    "fmla v18.4s, v24.4s, v26.4s\n\t" \
    "fmla v19.4s, v24.4s, v26.4s\n\t" \
    "fmla v20.4s, v24.4s, v26.4s\n\t" \
    "fmla v21.4s, v24.4s, v26.4s\n\t" \
    "fmla v22.4s, v24.4s, v26.4s\n\t" \
    "fmla v23.4s, v24.4s, v26.4s\n\t" \
    "fmla v0.4s, v24.4s, v25.4s\n\t" \
    "fmla v1.4s, v24.4s, v25.4s\n\t" \
    "fmla v2.4s, v24.4s, v25.4s\n\t" \
    "fmla v3.4s, v24.4s, v25.4s\n\t" \
    "fmla v4.4s, v24.4s, v25.4s\n\t" \
    "fmla v5.4s, v24.4s, v25.4s\n\t" \
    "fmla v6.4s, v24.4s, v25.4s\n\t" \
    "fmla v7.4s, v24.4s, v25.4s\n\t" \
    "fmla v16.4s, v24.4s, v25.4s\n\t" \
    "fmla v17.4s, v24.4s, v25.4s\n\t" \
    "fmla v18.4s, v24.4s, v25.4s\n\t" \
    "fmla v19.4s, v24.4s, v25.4s\n\t" \
    "fmla v20.4s, v24.4s, v25.4s\n\t" \
    "fmla v21.4s, v24.4s, v25.4s\n\t" \
    "fmla v22.4s, v24.4s, v25.4s\n\t" \
    "fmla v23.4s, v24.4s, v25.4s\n\t"

#define INDEP_FMAS 32
#define INDEP_INSNS (INDEP_FMAS + 2)

static uint64_t __attribute__((noinline))
indep16_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_CHAIN_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        INDEP16_BODY
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        "fmov %w[out], s0\n\t"
        : [out] "=r"(result)
        : [iters] "r"(iters)
        : FP_CHAIN_CLOBBERS);

    return result;
}

int main(void)
{
    bench_banner("indep16");
    printf("path=independent fmas/iteration=%u dependent=0 "
           "insns/iteration=%u\n", INDEP_FMAS, INDEP_INSNS);
    bench_run(indep16_bench);
    return 0;
}
