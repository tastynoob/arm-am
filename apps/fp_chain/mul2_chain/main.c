/*
 * FMA second-multiplicand (Vm) feedback chain.
 *
 * The previous result is the second multiplicand of the next FMLA.  The body
 * is the ported case's 16-deep chain repeated twice, i.e. 32 dependent FMLAs
 * per iteration.
 */
#include "common.h"

#define MUL2_CHAIN \
    ".rept 2\n\t" \
    "fmla v0.4s, v26.4s, v23.4s\n\t" \
    "fmla v1.4s, v25.4s, v0.4s\n\t" \
    "fmla v2.4s, v25.4s, v1.4s\n\t" \
    "fmla v3.4s, v25.4s, v2.4s\n\t" \
    "fmla v4.4s, v25.4s, v3.4s\n\t" \
    "fmla v5.4s, v25.4s, v4.4s\n\t" \
    "fmla v6.4s, v25.4s, v5.4s\n\t" \
    "fmla v7.4s, v25.4s, v6.4s\n\t" \
    "fmla v16.4s, v25.4s, v7.4s\n\t" \
    "fmla v17.4s, v25.4s, v16.4s\n\t" \
    "fmla v18.4s, v25.4s, v17.4s\n\t" \
    "fmla v19.4s, v25.4s, v18.4s\n\t" \
    "fmla v20.4s, v25.4s, v19.4s\n\t" \
    "fmla v21.4s, v25.4s, v20.4s\n\t" \
    "fmla v22.4s, v25.4s, v21.4s\n\t" \
    "fmla v23.4s, v25.4s, v22.4s\n\t" \
    ".endr\n\t"

#define MUL2_FMAS 32
#define MUL2_DEPENDENT 32
#define MUL2_INSNS (MUL2_FMAS + 2)

static uint64_t __attribute__((noinline))
mul2_chain_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_CHAIN_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        MUL2_CHAIN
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
    bench_banner("mul2_chain");
    printf("path=vm fmas/iteration=%u dependent=%u insns/iteration=%u\n",
           MUL2_FMAS, MUL2_DEPENDENT, MUL2_INSNS);
    bench_run(mul2_chain_bench);
    return 0;
}
