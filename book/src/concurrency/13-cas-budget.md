<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./13-cas-budget.html
[English]: ../en/concurrency/13-cas-budget.html

# 用 CAS 防止超卖 - compare_exchange

两个请求各要 3 个名额，库存为 5。C++11 原子比较交换能把“足够才扣减”变成一次有条件的提交。对读并发书第 5、7 章。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/13-cas-budget.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/13-cas-budget/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

若先 load 判断、再 fetch_sub，两个请求都可能看到 5，最终余额为 -1。每次访问都是原子的，组合起来仍破坏了不变量。

## 一、基础用法和场景

把 `seen` 当作本轮预期。成功时比较与写入同属一次读改写操作。失败时函数将观察值写回 `seen`，下一轮必须重新判断余额并重新计算目标值。弱比较允许伪失败，适合这种循环。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

bool reserve(std::atomic<int>& left, int n) {
    if (n <= 0) return false;
    int seen = left.load(std::memory_order_relaxed);
    while (seen >= n) {
        if (left.compare_exchange_weak(seen, seen - n,
                std::memory_order_relaxed, std::memory_order_relaxed))
            return true;
    }
    return false;
}

bool run_case() {
    std::atomic<int> left{5};
    auto a = std::async(std::launch::async, [&] { return reserve(left, 3); });
    bool b = reserve(left, 3);
    return a.get() != b && left.load() == 2 && !reserve(left, 0)
        && reserve(left, 2) && !reserve(left, 1) && left.load() == 0;
}

int main() { return !run_case(); }
```

**推演结果**

设两边都读到 5，先成功的一方写 2。另一方再用 5 比较会失败，预期被改成 2，循环退出。没有竞争时也只会成功一次。接着验证拒绝零、恰好用完和耗尽后拒绝。

## 二、真实案例 - MSVC STL `<atomic>`

[atomic · L2237-L2240](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L2237-L2240) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    bool compare_exchange_weak(
        _Ty& _Expected, const _Ty _Desired, const memory_order _Success, const memory_order _Failure) noexcept {
        return this->compare_exchange_strong(_Expected, _Desired, _Combine_cas_memory_orders(_Success, _Failure));
    }
```

这个实现把 weak 转给 strong，属于允许的实现选择。可移植代码仍应处理弱操作的伪失败。观察第一个形参是可写引用。

## 三、注意事项

`relaxed` 仅用于独立整数预算，成功不承担发布其他数据的任务。失败路径是读操作，不能使用 release 或 acq_rel。这里没有处理指针 ABA 或回收，原子类型是否无锁也取决于实现。

## 四、练习代码

- 0 - [在每次尝试前检查余额，比较失败后基于新观察值重算。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/13-cas-budget/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/13-cas-budget/0.cpp`

```bash
d2x checker concurrency-13-cas-budget-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

先读[发布与可见性](./04-memory-model.md)，再对照[逻辑竞争](./10-testing-debugging.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
