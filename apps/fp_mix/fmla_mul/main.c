/*
 * FMLA/FMUL pair mix.
 *
 * The two classes alternate.  FMLA reads its destination, so each FMLA
 * destination is revisited every 12 instructions.
 */
#include "common.h"

#define FMLA_MUL \
    ".rept 4\n\t" \
    "fmla v0.4s, v30.4s, v31.4s\n\t" \
    "fmul v1.4s, v30.4s, v31.4s\n\t" \
    "fmla v2.4s, v30.4s, v31.4s\n\t" \
    "fmul v3.4s, v30.4s, v31.4s\n\t" \
    "fmla v4.4s, v30.4s, v31.4s\n\t" \
    "fmul v5.4s, v30.4s, v31.4s\n\t" \
    "fmla v6.4s, v30.4s, v31.4s\n\t" \
    "fmul v7.4s, v30.4s, v31.4s\n\t" \
    "fmla v16.4s, v30.4s, v31.4s\n\t" \
    "fmul v17.4s, v30.4s, v31.4s\n\t" \
    "fmla v18.4s, v30.4s, v31.4s\n\t" \
    "fmul v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define FMLA_MUL_OPS 48
#define FMLA_MUL_INSNS (FMLA_MUL_OPS + 2)

static uint64_t __attribute__((noinline))
fmla_mul_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        FMLA_MUL
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        "fmov %w[out], s0\n\t"
        : [out] "=r"(result)
        : [iters] "r"(iters)
        : FP_MIX_CLOBBERS);

    return result;
}

int main(void)
{
    bench_banner("fmla_mul");
    printf("mix=fmla_mul ops/iteration=%u insns/iteration=%u\n",
           FMLA_MUL_OPS, FMLA_MUL_INSNS);
    bench_run(fmla_mul_bench);
    return 0;
}
