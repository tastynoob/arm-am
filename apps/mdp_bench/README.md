# MDP Mini Bench 设计思路

## 三类算法逻辑简单介绍

### LPT

​	Load PC 查 **Store 距离**（`stid_delta`），```Load_stid - Store_stid = stid_delta ```，之后根据 stid_delta 查表判定是否出现依赖。

### PHAST

​	发生违例时，根据 Store 和 Load 之间有多少个分支，选出一个历史长度 H，之后用 Load + H 历史长度的分支做哈希，之后记录依赖的 Store 的delta。看起来逻辑相比于 LPT，增加了对分支的判定，防止 A/B 分支对 LPT 的影响。

### StoreSet

​	简单的说就是，StoreSet 把发生过违例的 Load 和 Store 放到同一个组，组号叫 SSID。之后每次 Store 查到自己有 SSID，就把自己放到 LFST 中，之后 Load 会LFST 中检查在途的 Store，判定自己是否违例。

## Mini-Bench 设计思路

> A/B 测试环境：gem5 HEAD `a89e75a`，`configs/example/idealkmhv3_arm.py`，只切换 `EnablePHASTMDP`（true = PHAST，false = StoreSet）。违例数为整次运行累计，含启动和打印代码约 6–9 次。

### 基础测试

> [!CAUTION] 
>
> 这里只测试最基础的情况，训练速度，和遗忘速度。

#### fixed_dist_raw

- 目标：训练速度
- 构造：使用一个慢的 Store 写地址 A + N 条无关的 Store + Load 读地址 A。真依赖关系
- 测试点：各算法学会违例的速度是否一致。这里考虑使用 N 轮和 K 组。同一组 PC 组合训练 N 轮（4/6/8，不能太多，太多后面训练完成会影响看到的差异），之后增加 K 组不同的 PC，这样可以放大训练速度。
- A/B 结果（K=16）：learn 阶段 IPC，N=4/6/8 时 PHAST 为 1.02/1.06/1.08，StoreSet 为 0.94/1.00/1.03；learned 阶段两者都是 1.13。全程违例 PHAST 23 次，StoreSet 40–43 次（每组多违例约 1 次，符合两步合并）。

#### phase_decay

- 目标：遗忘速度
- 构造：在 fixed_dist_raw 的基础上，N 轮做训练，M 轮做衰减，O 轮做稳态。
- 测试点：三种算法中 LPT 和 PHAST 具有阈值衰减和增加功能，在 M 轮中使其预测失败，之后在 O 轮看看Load 是否还会等待 Store。预期可能为 LPT 和 PHAST 基本一致，StoreSet 在没有其他项踢出它的情况下，应该会出现后期白等。
- A/B 结果：decay 阶段 IPC PHAST 2.80，StoreSet 1.21；`mdpFalseDepAtCommit` PHAST 256（= 16 组 × 16 轮衰减），StoreSet 1032（64 轮全部假等）。

### 扩展

> [!Caution]
>
> 这里对 MDP 算法特性稍微做一些扩展

#### path_var_dist

- 目标：Load 依赖不同路径上，且距离不同的 Store
- 构造：尝试构造两个分支跳转同一个 Load，两个分支有不同的 Store 被依赖，且与 Load 的距离不同。
- 测试点：LPT 可能没有考虑多依赖或者不同分支依赖。其只记录一个 stid 差值。其在这种极端情况效果可能不如另外两者。
- A/B 结果：PHAST 与 StoreSet IPC 都是 2.00，`mdpFalseDepAtCommit` 都是 0，两者都不会等无关的慢 Store。gem5 中没有 LPT，差异需在 N2 上对比。

#### path_alt_same_st

- 目标：测试 Load 与 Store 之间通过分支做奇偶校验，奇数轮真依赖，偶数轮假依赖（测量前先单独跑一遍不别名的循环，预热分支预测器）。
- 构造：Store 和 Load 的距离相同，但是在其中一只分支把依赖链取消。
- 测试点：PHAST 会考虑之间的分支路径，另外两者不会。
- A/B 结果：PHAST IPC 1.88、`mdpFalseDepAtCommit` 0；StoreSet IPC 1.14、`mdpFalseDepAtCommit` 1998（无依赖的那一半轮次全部假等）。
- 扩展：两条不同路径但距离相同的 PC 组合，把分支奇偶放在 Store 之前。

### 未实现

> [!Caution]
>
> 这里有未实现的一些测试思路，设计稍微复杂一些，就不做教程实现了。

#### multi_producer

- 目标：测试 Load 依赖两个不同的 Store。
- 构造：尝试构造 sd_0 + sd_1 + sd_2 + ld_0，其中 ld 依赖 1 2，其中尝试将 sd_0 的计算时间拉到最慢，尽量比 sd_1/2 慢。
- 测试点：LPT 只能依赖一个 Store，如果依赖多个可能会降级等待所有 Store（未确定）。所以需要一个 sd_0 拉长等待时间。

#### capacity_sweep

- 目标：表项打满测试。
- 构造：尝试用不同的依赖 PC 组合打满表项，使其尝试踢出。