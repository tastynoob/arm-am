/*
 * Four-stream explicit-address scalar load.
 *
 * The same four streams as post4, but each pointer update is a separate ADD.
 * It is the four-stream control for the post-index form.
 */
#include "common.h"

#define EXPLICIT4 \
    ".rept 8\n\t" \
    "ldr x5, [x1]\n\t" \
    "add x1, x1, #8\n\t" \
    "ldr x6, [x2]\n\t" \
    "add x2, x2, #8\n\t" \
    "ldr x7, [x3]\n\t" \
    "add x3, x3, #8\n\t" \
    "ldr x8, [x4]\n\t" \
    "add x4, x4, #8\n\t" \
    ".endr\n\t"

#define EXPLICIT4_LOADS 32
#define EXPLICIT4_INSNS (2 * EXPLICIT4_LOADS + 6)

static uint64_t __attribute__((noinline))
explicit4_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        POST_SETUP4
        EXPLICIT4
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
    bench_banner("explicit4");
    bench_warm_buffer();
    printf("post=no streams=4 form=ldr loads/iteration=%u "
           "insns/iteration=%u\n", EXPLICIT4_LOADS, EXPLICIT4_INSNS);
    bench_run(explicit4_bench);
    return 0;
}
