/*
 * Single-stream explicit-address load.
 *
 * The same 32 loads as post1, but the pointer update is a separate ADD.  It
 * is the control for the single-stream post-index form; both have the same
 * serial address chain, while this body executes 32 extra ADD instructions.
 */
#include "common.h"

#define EXPLICIT1 \
    ".rept 8\n\t" \
    "ldr x5, [x1]\n\t" \
    "add x1, x1, #8\n\t" \
    "ldr x6, [x1]\n\t" \
    "add x1, x1, #8\n\t" \
    "ldr x7, [x1]\n\t" \
    "add x1, x1, #8\n\t" \
    "ldr x8, [x1]\n\t" \
    "add x1, x1, #8\n\t" \
    ".endr\n\t"

#define EXPLICIT1_LOADS 32
#define EXPLICIT1_INSNS (2 * EXPLICIT1_LOADS + 3)

static uint64_t __attribute__((noinline))
explicit1_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP1
        EXPLICIT1
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        POST_SINK
        : [out] "=r"(result)
        : [iters] "r"(iters), [base] "r"(bench_buffer)
        : POST_CLOBBERS);

    return result;
}

int main(void)
{
    bench_banner("explicit1");
    bench_warm_buffer();
    printf("post=no streams=1 form=ldr loads/iteration=%u "
           "insns/iteration=%u\n", EXPLICIT1_LOADS, EXPLICIT1_INSNS);
    bench_run(explicit1_bench);
    return 0;
}
