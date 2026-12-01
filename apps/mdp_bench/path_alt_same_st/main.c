#include "common.h"

void run(uint64_t *load_addr,       /* x0：A，Load 总是读这里 */
         uint64_t *odd_store_addr,  /* x1：奇数轮 Store 写这里 */
         uint64_t *even_store_addr, /* x2：偶数轮 Store 写这里 */
         uint64_t iters,            /* x3：轮数 */
         uint64_t zero_mask);       /* x4：运行时才知道是 0 的掩码 */

__asm__(
"    .pushsection .text\n"
"run:\n"
"    mov  x9, #0\n"               /* x9 = 迭代计数 */
"    mov  x10, #1\n"              /* x10 保存初值 */
"    mov  x11, #0\n"              /* x11 = 恒 0 依赖链 */
"1:\n"
"    tst  x9, #1\n"               /* 判断奇偶，结果给下一条 csel 用 */
"    csel x13, x1, x2, ne\n"      /* 奇数轮 x13 = x1（odd_store_addr）；偶数轮 x13 = x2（even_store_addr） */
"    add  x13, x13, x11\n"        /* 再加依赖链（值为 0） */
"    .rept 10\n"                  /* 慢 Store：地址约 20c 后就绪 */
"    add  x13, x13, #1\n"         /* 加1减1无效操作，但是cpu需要实际执行 */
"    sub  x13, x13, #1\n"
"    .endr\n"
"    str  x10, [x13]\n"           /* 唯一的一条 Store：PC 固定，只有写的地址在奇偶轮之间变化 */
"    tbnz x9, #0, 2f\n"           /* 偶数轮 → 不跳，执行下面的 nop；奇数轮 → 跳过 nop 到 2:。只为在分支历史里留下奇偶信息 */
"    nop\n"                      /* 让跳/不跳的下一条 PC 不同，否则预测错也不会被纠正，历史里永远记成"不跳" */
"2:\n"
"    add  x15, x0, x11\n"         /* Load 地址 = load_addr + 依赖链，立即就绪 */
"    ldr  x14, [x15]\n"           /* 唯一的一条 Load：总是读 load_addr */
"    and  x11, x14, x4\n"         /* x11 = Load 结果 & zero_mask：恒 0，但依赖本轮 Load */
"    add  x10, x10, #1\n"         /* 下次写入不同值 */
"    add  x9, x9, #1\n"
"    cmp  x9, x3\n"               /* for (x9 = 0; x9 < iters; x9++) */
"    b.lo 1b\n"
"    ret\n"
"    .size run, .-run\n"
"    .popsection\n");

int main(void)
{
    uint64_t c, i;

    warm_slots(); // 预热 Dcache

    /* 预热分支预测：两种 Store 都写 slot 1，不和 Load（slot 0）同址，不会违例、不训练 MDP，
     * 只让分支预测器学会 tbnz 的奇偶交替。 */
    run(slot[0], slot[1], slot[1], 4000, zero_mask);

    /* 核心测试：奇数轮 Store 写 slot 0（真依赖），偶数轮写 slot 1（无依赖）。
     * 真依赖放在奇数轮：再次进入循环的第 0 轮（偶数轮）tbnz 最容易预测错，
     * 而 gem5 会把预测错的分支从历史里删掉；让这一轮不产生违例，
     * PHAST 第一次违例时才能看到正确的分支历史（实测：真依赖放偶数轮则 PHAST 学不会）。 */
    c = am_read_cycles();
    i = am_read_instret();
    run(slot[0], slot[0], slot[1], 4000, zero_mask);
    report("steady", am_read_cycles() - c, am_read_instret() - i,
           4000);

    return 0;
}
