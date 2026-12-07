#include "common.h"

void run(uint64_t *shared_addr,     /* x0：A，Store1/Store2 写、Load 读的地址 */
         uint64_t *fast_store_addr, /* x1：B，路径 0 的快 StoreB 写的地址 */
         uint64_t *unrelated_addr,  /* x2：C，路径 1 的无关慢 StoreC 写的地址 */
         uint64_t iters,            /* x3：轮数 */
         uint64_t zero_mask);       /* x4：运行时才知道是 0 的掩码 */

__asm__(
"    .pushsection .text\n"
"run:\n"
"    mov  x9, #0\n"               /* x9 = 迭代计数 */
"    mov  x10, #1\n"              /* x10 保存初值 */
"    mov  x11, #0\n"              /* x11 = 恒 0 依赖链 */
"1:\n"
"    tbnz x9, #0, 2f\n"           /* 迭代次数最低位为1则跳转，为0则不跳。偶数路径 0，奇数路径 1 */
"    add  x13, x0, x11\n"         /* 路径 0：Store1 地址 = A + 依赖链 */
"    .rept 10\n"                  /* Store1 地址约 20c 后就绪 */
"    add  x13, x13, #1\n"         /* 加1减1无效操作，但是cpu需要实际执行 */
"    sub  x13, x13, #1\n"
"    .endr\n"
"    str  x10, [x13]\n"           /* Store1 写 A：本路径真正的生产者，离 Load 隔 1 条 Store */
"    str  x10, [x1]\n"            /* StoreB 写 B：快，与 Load 无关 */
"    cbz  xzr, 3f\n"              /* xzr 恒为 0，一定跳转；条件分支会进入 PHAST 分支历史（b 不会） */
"2:\n"
"    add  x13, x2, x11\n"         /* 路径 1：StoreC 地址 = C + 依赖链 */
"    .rept 20\n"                  /* StoreC 地址约 40c 后就绪 */
"    add  x13, x13, #1\n"
"    sub  x13, x13, #1\n"
"    .endr\n"
"    str  x10, [x13]\n"           /* StoreC 写 C：很慢，与 Load 无关；位置正好是路径 0 里 Store1 的距离 */
"    add  x15, x0, x11\n"         /* Store2 地址 = A + 依赖链 */
"    .rept 6\n"                   /* Store2 地址约 12c 后就绪 */
"    add  x15, x15, #1\n"
"    sub  x15, x15, #1\n"
"    .endr\n"
"    str  x10, [x15]\n"           /* Store2 写 A：本路径真正的生产者，紧挨着 Load */
"    cbz  xzr, 3f\n"              /* 同上：恒跳转，让两条路径在分支历史里可区分 */
"3:\n"
"    add  x15, x0, x11\n"         /* 两条路径共用的 Load，地址 = A + 依赖链，立即就绪 */
"    ldr  x14, [x15]\n"           /* 快 Load */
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

    /* A = slot 0，B = slot 1，C = slot 2；偶数轮、奇数轮交替走两条路径。 */
    c = am_read_cycles();
    i = am_read_instret();
    run(slot[0], slot[1], slot[2], 4000, zero_mask);
    report("steady", am_read_cycles() - c, am_read_instret() - i,
           4000);

    return 0;
}
