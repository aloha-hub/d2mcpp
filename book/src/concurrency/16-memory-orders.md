<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./16-memory-orders.html
[English]: ../en/concurrency/16-memory-orders.html

# 六种内存序与双向发布 - memory orders

C++11 引入 `std::memory_order`。对读原书第 5 章，用一次带回执的交接区分指针依赖、普通数据发布和独立计数。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/memory_order) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/16-memory-orders.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/16-memory-orders/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

同一个原子槽先交给读者一个地址，再把空指针交还给写者。两个方向都要传递普通数据。要判断哪些访问安全，先画出每次读取取到的是哪次写入。

## 一、基础用法和场景

| 内存序 | 在这个协议中承担什么工作 |
| --- | --- |
| `relaxed` | 累计次数。每个原子对象各有修改顺序，不替其他对象传递可见性。 |
| `consume` | C++11–23 中，读取发布的地址后，沿数据依赖访问 `*p`。 |
| `acquire` | 读到回执对应的空指针后，后续读取能看到 `receipt`。 |
| `release` | 在指针发布前完成 `payload` 和 `factor` 的写入。 |
| `acq_rel` | 一次读改写接收写者的发布，同时发布读者的回执。 |
| `seq_cst` | 默认序。所有顺序一致操作参与同一全序，读具备 acquire 语义，写具备 release 语义。 |

练习刻意让读者在 `exchange` **之后**才读 `factor`，它的地址不依赖 `p`。新代码可直接用 acquire 读取指针。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>
#include <thread>

bool run_case() {
    constexpr auto count_order = std::memory_order_relaxed;
    constexpr auto exchange_order = std::memory_order_acq_rel;
    constexpr auto publish_order = std::memory_order_release;
    constexpr auto receive_order = std::memory_order_acquire;
    static_assert(count_order == std::memory_order_relaxed, "count only");
    static_assert(exchange_order == std::memory_order_acq_rel, "read and publish");
    static_assert(publish_order == std::memory_order_release, "publish payload");
    static_assert(receive_order == std::memory_order_acquire, "read receipt");

    int payload = 0, factor = 0, receipt = 0;
    std::atomic<int*> slot{nullptr};
    std::atomic<int> copies{0};
    auto reader = std::async(std::launch::async, [&] {
        int* p;
        while (!(p = slot.load(std::memory_order_consume)))
            std::this_thread::yield();
        receipt = *p;
        copies.fetch_add(1, count_order);
        int* old = slot.exchange(nullptr, exchange_order);
        return old == p && receipt * factor == 42;
    });
    payload = 7;
    factor = 6;
    slot.store(&payload, publish_order);
    while (slot.load(receive_order) != nullptr)
        std::this_thread::yield();
    const int echoed = receipt;
    return reader.get() && echoed == 7
        && copies.load(std::memory_order_seq_cst) == 1;
}

int main() { return !run_case(); }
```

**推演结果**

写者先存入 `&payload`，自己的后续 load 受该槽的写读一致性约束，不会倒退到初始空值。读者是唯一清空槽的人，其 exchange 读到发布的地址，因而能读到 6。写者看到新的空值就能在 `get()` 前读到回执 7。末尾计数已有 `get()` 同步，改用 relaxed 读取也够用。

## 二、真实案例 - MSVC STL `<atomic>`

[atomic · L296-L310](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L296-L310) （有删节，宏和内部名称沿用仓库快照）。

```cpp
inline void _Check_load_memory_order(const memory_order _Order) noexcept {
    switch (_Order) {
    case memory_order_relaxed:
    case memory_order_consume:
    case memory_order_acquire:
    case memory_order_seq_cst:
        // nothing to do
        break;
    case memory_order_release:
    case memory_order_acq_rel:
    default:
        _INVALID_MEMORY_ORDER;
        break;
    }
}
```

这个检查函数列出了普通 load 可以用的序。它没有写入面，无法承担 release。普通 store 只能用 relaxed、release 或 seq_cst。CAS 的失败路径同样只读。

## 三、注意事项

只判断 `p != nullptr` 不能把与地址无关的读取变成数据依赖。不要靠一次测试跑通来削弱内存序。`yield` 只给调度器提示，正确性依赖原子协议，完成时间没有上界。顺序一致也无法把多个独立操作合并成事务。

## 进阶实验 · 两位生产者，谁能读到完整结果

两个线程各写一个普通整数，只写一次。谁先发现两个值都准备好了，谁就能读出总和。约定输入为小正整数，和可表示，0 表示尚未齐全。能否只用一个原子位图，让每位生产者都无需等待？

| 位图的修改顺序 | 普通写入 | `fetch_or` 写出的值 | 随后的 `poll` |
| --- | --- | --- | --- |
| A 先 | `values_[0] = 15` | 01 | 可能看到 01，也可能看到 11 |
| B 后 | `values_[1] = 27` | 11 | 必须看到 11 |

1. 读改写操作读取修改顺序中紧邻的前值，因此第二次置位保留了第一次的位。
2. 第二次读改写属于第一次 release 开头的**释放序列**，它自己也执行 release。读到 11 的 acquire 与两次发布都同步，两个普通写入都先行发生于求和。
3. 第二位发布者的读取排在自己的置位之后。写读一致性排除了退回 01 的可能，所以至少有一人得到总和。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

constexpr auto mark = std::memory_order_release;
constexpr auto inspect = std::memory_order_acquire;
constexpr unsigned both = 1u | 2u;
static_assert(mark == std::memory_order_release, "publish without acquiring");
static_assert(inspect == std::memory_order_acquire, "receive both writes");
static_assert(both == 3u, "require both producers");

class PairSum {
    int values_[2] = {};
    std::atomic<unsigned> ready_{0};
public:
    int poll() const {
        if (ready_.load(inspect) != both) return 0;
        return values_[0] + values_[1];
    }

    template<unsigned I>
    int publish(int value) {
        static_assert(I < 2, "one slot per producer");
        values_[I] = value;
        ready_.fetch_or(1u << I, mark);
        return poll();
    }
};

bool run_case() {
    PairSum left, right;
    if (left.poll() != 0 || left.publish<0>(12) != 0 ||
        left.publish<1>(30) != 42 || right.publish<1>(6) != 0 ||
        right.publish<0>(4) != 10) return false;

    PairSum joint;
    auto producer = std::async(std::launch::async, [&] {
        return joint.publish<0>(15);
    });
    const int b = joint.publish<1>(27);
    const int a = producer.get();
    return (a == 0 || a == 42) && (b == 0 || b == 42) &&
           (a == 42 || b == 42) && joint.poll() == 42;
}

int main() { return !run_case(); }
```

**检查论证。** 若把置位拆成 load 再 store，双方可能都从 00 出发，最后只剩一位。即便强制第二次 store 写出 11，跨线程的普通原子 store 也接不上第一位发布者的释放序列。不能凭掩码相同就读取普通数据。

测试在 `get()` 之前就执行 B 的读取，并固定两种串行顺序作为对照。静态断言拦截会让普通访问失去同步的答案。此设计只用一轮，两个读者都可能得到 42。若求和后要扣款一次，还需要单独选出唯一执行者。重置位图前也必须确保旧读者已退出。

## 四、练习代码

- 0 - [为计数、双向交换、发布和回执读取分别选择满足协议的最弱内存序。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/16-memory-orders/0.cpp)
- 1 - [选取发布位图和读取结果所需的最弱内存序，要求两个完成位齐全。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/16-memory-orders/1.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/16-memory-orders/0.cpp`

```bash
d2x checker concurrency-16-memory-orders-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照[单向发布](./04-memory-model.md)和[条件更新](./13-cas-budget.md)。实现通常把 consume 提升为 acquire。C++26 将 consume 弃用并赋予 acquire 语义，背景见 [WG21 P3475R2](https://wg21.link/p3475r2)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
