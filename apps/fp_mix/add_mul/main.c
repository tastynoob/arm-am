/*
 * FADD/FMUL pair mix.
 *
 * The two classes alternate; both only write their destination, so the body
 * has no true dependencies (the WAW pairs are renamed).
 */
#include "common.h"

#define ADD_MUL \
    ".rept 4\n\t" \
    "fadd v0.4s, v30.4s, v31.4s\n\t" \
    "fmul v1.4s, v30.4s, v31.4s\n\t" \
    "fadd v2.4s, v30.4s, v31.4s\n\t" \
    "fmul v3.4s, v30.4s, v31.4s\n\t" \
    "fadd v4.4s, v30.4s, v31.4s\n\t" \
    "fmul v5.4s, v30.4s, v31.4s\n\t" \
    "fadd v6.4s, v30.4s, v31.4s\n\t" \
    "fmul v7.4s, v30.4s, v31.4s\n\t" \
    "fadd v16.4s, v30.4s, v31.4s\n\t" \
    "fmul v17.4s, v30.4s, v31.4s\n\t" \
    "fadd v18.4s, v30.4s, v31.4s\n\t" \
    "fmul v19.4s, v30.4s, v31.4s\n\t" \
    ".endr\n\t"
#define ADD_MUL_OPS 48
#define ADD_MUL_INSNS (ADD_MUL_OPS + 2)

static uint64_t __attribute__((noinline))
add_mul_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        FP_MIX_SETUP
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        ADD_MUL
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
    bench_banner("add_mul");
    printf("mix=add_mul ops/iteration=%u insns/iteration=%u\n",
           ADD_MUL_OPS, ADD_MUL_INSNS);
    bench_run(add_mul_bench);
    return 0;
}
