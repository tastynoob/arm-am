#include "common.h"

void run(uint64_t *slow_store_addr,   /* x0：慢 Store 写的地址 */
         uint64_t *load_addr,         /* x1：快 Load 读的地址；与 x0 相同即为真依赖 */
         uint64_t *filler_store_addr, /* x2：3 条无关快 Store 写的地址（连续 3 条 cache line） */
         uint64_t zero_mask,          /* x3：运行时才知道是 0 的掩码 */
         uint64_t first_value);       /* x4：Store 写入的第一个值，之后每轮 +1 */

__asm__(
"    .pushsection .text\n"
"run:\n"
"    mov  x10, x4\n"              /* x10 保存初值 */
"    mov  x11, #0\n"              /* x11 = 恒 0 依赖链 */
"    .rept 16\n"                  /* 16 份展开 = 16 组全新的 Store/Load PC */
"    mov  x9, #0\n"               /* x9 = 组内循环迭代计数 */
"1:\n"
"    add  x13, x0, x11\n"         /* Store 地址 = slow_store_addr + 依赖链（值为 0） */
"    .rept 10\n"                  /* 慢 Store：地址约 20c 后就绪 */
"    add  x13, x13, #1\n"         /* 加1减1无效操作，但是cpu需要实际执行 */
"    sub  x13, x13, #1\n"
"    .endr\n"
"    str  x10, [x13]\n"           /* 这条 Store 的地址依赖 x13，前面 20 条无效加减让它的地址晚约 20c 才就绪 */
"    str  x10, [x2]\n"            /* 3 条无关快 Store，距离固定为 3 */
"    str  x10, [x2, #64]\n"
"    str  x10, [x2, #128]\n"
"    add  x15, x1, x11\n"         /* Load 地址 = load_addr + 依赖链，立即就绪 */
"    ldr  x14, [x15]\n"           /* 快 Load */
"    and  x11, x14, x3\n"         /* x11 = Load 结果 & zero_mask：恒 0，但依赖本轮 Load */
"    add  x10, x10, #1\n"         /* 下次写入不同值 */
"    add  x9, x9, #1\n"
"    cmp  x9, #4\n"               /* for (x9 = 0; x9 < 4; x9++)：每组每次调用跑 4 轮 */
"    b.lo 1b\n"
"    .endr\n"                     /* 展开结束：16 份代码相同但 PC 不同，MDP 对每一组都要从零学习 */
"    ret\n"
"    .size run, .-run\n"
"    .popsection\n");

int main(void)
{
    uint64_t c, i;

    warm_slots(); // 预热 Dcache

    /* Store 写和 Load 读不同地址，不会训练 MDP，这里预热 ICache、TLB 和分支预测 */
    run(slot[1], slot[0], slot[2], zero_mask, 1);

    /* train（不计时）：Store 与 Load 都用 slot 0（真依赖），每组 4 轮。
     * LPT 分配即置 15、PHAST 分配/预测正确即置 16，StoreSet 第 2 次违例完成合并，4 轮足够。 */
    run(slot[0], slot[0], slot[2], zero_mask, 1000);

    /* decay：同样的代码，Store 改写 slot 1，依赖消失；连续调用 16 次（每组共 64 轮），整体计时一次。
     * LPT/PHAST 约 16 轮后停止假等，StoreSet 不会遗忘，64 轮全部假等。 */
    c = am_read_cycles();
    i = am_read_instret();
    for (int k = 0; k < 16; k++) {
        run(slot[1], slot[0], slot[2], zero_mask, 2000 + 64 * k);
    }
    report("decay", am_read_cycles() - c, am_read_instret() - i, 16 * 64);

    return 0;
}
