#include <bench.h>

static uint64_t slot[64][8] __attribute__((aligned(64)));   /* 4K 没有超过DCache大小，64 条 cache line，slot[k] 是第 k 条 */
static volatile uint64_t zero_mask = 0;                      /* 增加volatile，控制编译器不要优化这个参数 */

// 预热，读取到Cache中，防止Cache Miss影响测试结果
static inline void warm_slots(void) { for (int k = 0; k < 64; k++) slot[k][0] = 0x10000 + k; }
static inline void report(const char *phase, uint64_t cycles, uint64_t instret, uint64_t iters)
{
    bench_format(cycles, instret, "phase=%s iters=%lu cycles=%lu instret=%lu",
                 phase, iters, cycles, instret);
}
