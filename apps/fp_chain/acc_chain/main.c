/*
 * FMA accumulator-feedback chain.
 *
 * The loop-carried result is the accumulator (Vd) of the next FMLA, so the
 * body is one chain of 256 dependent FMLAs.  The two multipliers alternate to
 * keep the addend moving; each pair adds exactly zero to v0.
 */
#include "common.h"

#define ACC_CHAIN \
    ".rept 128\n\t" \
    "fmla v0.4s, v24.4s, v26.4s\n\t" \
    "fmla v0.4s, v24.4s, v25.4s\n\t" \
    ".endr\n\t"

#define ACC_FMAS 256
#define ACC_INSNS (ACC_FMAS + 2)

static uint64_t __attribute__((noinline))
acc_chain_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_CHAIN_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        ACC_CHAIN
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
    bench_banner("acc_chain");
    printf("path=acc fmas/iteration=%u dependent=%u insns/iteration=%u\n",
           ACC_FMAS, ACC_FMAS, ACC_INSNS);
    bench_run(acc_chain_bench);
    return 0;
}
