/*
 * Integer MADD/MUL mix with dependent MADD accumulators.
 *
 * Each 12-instruction block issues 4 MADD and 8 MUL instructions, repeated
 * 128 times for a 1536-instruction body.  The MADD accumulators x0, x3, x6
 * and x17 are true dependencies, updated once per block (distance 12), so the
 * MADD latency is hidden while the mix still measures multiplier throughput.
 * The MUL destinations only create renamed WAW.  Because the body carries
 * real dependencies it belongs to int_chain, not throughput.
 */
#include <bench.h>

#define MADD_MUL \
    ".rept 128\n\t" \
    "madd x0, x30, x29, x0\n\t" \
    "mul x1, x30, x29\n\t" \
    "mul x2, x30, x29\n\t" \
    "madd x3, x30, x29, x3\n\t" \
    "mul x4, x30, x29\n\t" \
    "mul x5, x30, x29\n\t" \
    "madd x6, x30, x29, x6\n\t" \
    "mul x7, x30, x29\n\t" \
    "mul x16, x30, x29\n\t" \
    "madd x17, x30, x29, x17\n\t" \
    "mul x18, x30, x29\n\t" \
    "mul x19, x30, x29\n\t" \
    ".endr\n\t"

#define MADD_MUL_MADD 512
#define MADD_MUL_MUL 1024
#define MADD_MUL_OPS (MADD_MUL_MADD + MADD_MUL_MUL)
#define MADD_MUL_INSNS (MADD_MUL_OPS + 2)

static uint64_t __attribute__((noinline))
madd_mul_bench(uint64_t iters)
{
    uint64_t result;

    __asm__ volatile(
        "mov x30, #1\n\t"
        "mov x29, #2\n\t"
        "mov x0, #0\n\t"
        "mov x1, #0\n\t"
        "mov x2, #0\n\t"
        "mov x3, #0\n\t"
        "mov x4, #0\n\t"
        "mov x5, #0\n\t"
        "mov x6, #0\n\t"
        "mov x7, #0\n\t"
        "mov x16, #0\n\t"
        "mov x17, #0\n\t"
        "mov x18, #0\n\t"
        "mov x19, #0\n\t"
        "mov x9, %[iters]\n\t"
        "1:\n\t"
        MADD_MUL
        "subs x9, x9, #1\n\t"
        "b.ne 1b\n\t"
        "mov %[out], x0\n\t"
        : [out] "=r"(result)
        : [iters] "r"(iters)
        : "x9", "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7",
          "x16", "x17", "x18", "x19", "x29", "x30", "cc", "memory");

    return result;
}

int main(void)
{
    bench_banner("madd_mul");
    printf("mix=madd_mul madd/iteration=%u mul/iteration=%u "
           "ops/iteration=%u insns/iteration=%u\n",
           MADD_MUL_MADD, MADD_MUL_MUL, MADD_MUL_OPS, MADD_MUL_INSNS);
    bench_run(madd_mul_bench);
    return 0;
}
