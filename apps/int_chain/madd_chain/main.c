/*
 * 64-bit integer MADD accumulator chain.
 *
 * The loop-carried result is the accumulator (Xa) of the next MADD: each
 * instruction reads x0 and writes x0, so the body is one chain of 256
 * dependent MADD instructions.  The two multipliers alternate and the pair
 * adds (-16 + 16) = 0, so x0 alternates between -8 and 8 and never overflows.
 */
#include <bench.h>

#define MADD_CHAIN \
    ".rept 128\n\t" \
    "madd x0, x24, x26, x0\n\t" \
    "madd x0, x24, x25, x0\n\t" \
    ".endr\n\t"

#define MADD_OPS 256
#define MADD_INSNS (MADD_OPS + 2)

static uint64_t __attribute__((noinline))
madd_chain_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x0, #8\n\t"
        "mov x24, #8\n\t"
        "mov x25, #2\n\t"
        "mov x26, #-2\n\t"
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        MADD_CHAIN
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        "mov %[out], x0\n\t"
        : [out] "=r"(result)
        : [iters] "r"(iters)
        : "x9", "x0", "x24", "x25", "x26",
          "cc", "memory");

    return result;
}

int main(void)
{
    bench_banner("madd_chain");
    printf("path=madd width=64 ops/iteration=%u dependent=%u "
           "insns/iteration=%u\n", MADD_OPS, MADD_OPS, MADD_INSNS);
    bench_run(madd_chain_bench);
    return 0;
}
