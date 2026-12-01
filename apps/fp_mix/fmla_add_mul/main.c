/*
 * FMLA/FADD/FMUL three-class mix.
 *
 * The ported 1536-op body cycles the three classes in a regular order.
 * FMLA reads its destination, so each FMLA destination is revisited every
 * 12 instructions.
 */
#include "common.h"

#define FMLA_ADD_MUL \
    ".rept 128\n\t" \
    "fmla v0.4s, v30.4s, v31.4s\n\t" \
    "fadd v1.4s, v30.4s, v31.4s\n\t" \
    "fmul v2.4s, v30.4s, v31.4s\n\t" \
    "fmla v3.4s, v30.4s, v31.4s\n\t" \
    "fadd v4.4s, v30.4s, v31.4s\n\t" \
    "fmul v5.4s, v30.4s, v31.4s\n\t" \
    "fmla v6.4s, v30.4s, v31.4s\n\t" \
    "fadd v7.4s, v30.4s, v31.4s\n\t" \
    "fmul v16.4s, v30.4s, v31.4s\n\t" \
    "fmla v17.4s, v30.4s, v31.4s\n\t" \
    "fadd v18.4s, v30.4s, v31.4s\n\t" \
    "fmul v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define FMLA_ADD_MUL_OPS 1536
#define FMLA_ADD_MUL_INSNS (FMLA_ADD_MUL_OPS + 2)

static uint64_t __attribute__((noinline))
fmla_add_mul_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        FMLA_ADD_MUL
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
    bench_banner("fmla_add_mul");
    printf("mix=fmla_add_mul ops/iteration=%u insns/iteration=%u\n",
           FMLA_ADD_MUL_OPS, FMLA_ADD_MUL_INSNS);
    bench_run(fmla_add_mul_bench);
    return 0;
}
