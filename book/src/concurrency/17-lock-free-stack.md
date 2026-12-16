<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./17-lock-free-stack.html
[English]: ../en/concurrency/17-lock-free-stack.html

# 无锁栈与批次回收 - Treiber stack

用 C++11 原子指针实现原书第 7 章的栈操作。先给节点安排足够长的生命周期，再分析多个线程如何竞争同一个栈顶。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/17-lock-free-stack.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/17-lock-free-stack/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

两个线程都看到栈顶 A，都记下后继 B。只允许一个线程弹出 A。即使它成功，另一个线程也可能刚准备读取 `A->next`，因此不能立刻释放或改写 A。

## 一、基础用法和场景

1. 构造时预留整个批次的节点。`used_` 单调递增，每次成功申请的下标只属于一个写者。
2. 发布前允许改写新节点，发布后只读。入栈 CAS 失败会把最新栈顶写回新节点的 `next`，下次直接重试。
3. 成功修改 `top_` 的 CAS 是相应操作的线性化点。出栈看见空指针即可报告空，失败时重新检查更新后的指针。
4. 调用者等所有使用者结束后才销毁整个栈，旧指针始终能安全解引用。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <future>
#include <vector>

template<std::size_t Capacity>
class BatchStack {
    struct Node { int value; Node* next; };
    std::array<Node, Capacity> nodes_{};
    std::atomic<std::size_t> used_{0};
    std::atomic<Node*> top_{nullptr};
public:
    bool try_push(int value) {
        auto i = used_.load();
        do {
            if (i == Capacity) return false;
        } while (!used_.compare_exchange_strong(i, i + 1));
        Node* fresh = &nodes_[i];
        fresh->value = value;
        fresh->next = top_.load();
        while (!top_.compare_exchange_strong(fresh->next, fresh)) {}
        return true;
    }

    bool try_pop(int& value) {
        Node* seen = top_.load();
        while (seen) {
            if (top_.compare_exchange_strong(seen, seen->next)) {
                value = seen->value;
                return true;
            }
        }
        return false;
    }

    bool uses_lock_free_atomics() const {
        return used_.is_lock_free() && top_.is_lock_free();
    }
};

bool run_case() {
    BatchStack<2> small;
    int item = -1;
    if (small.try_pop(item) || !small.try_push(5) || !small.try_push(7)
        || !small.try_pop(item) || item != 7 || !small.try_pop(item)
        || item != 5 || small.try_push(9)) return false;

    BatchStack<128> stack;
    auto fill = [&](int start) {
        for (int i = 0; i < 64; ++i)
            if (!stack.try_push(start + i)) return false;
        return true;
    };
    auto producer = std::async(std::launch::async, fill, 64);
    if (!fill(0) || !producer.get()) return false;
    auto drain = [&] {
        std::vector<int> items;
        int v;
        while (stack.try_pop(v)) items.push_back(v);
        return items;
    };
    auto consumer = std::async(std::launch::async, drain);
    auto items = drain();
    auto rest = consumer.get();
    items.insert(items.end(), rest.begin(), rest.end());
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return !stack.try_pop(item);
}

int main() { return !run_case(); }
```

**推演结果**

两次入栈依次弹出 7 和 5。此时栈为空，但节点配额已用完。大批次中两个生产者先并发入栈，再由两个消费者并发取出。排序后逐项核对能同时抓住丢失和重复，测试无需指定谁先取到哪一项。

## 二、真实案例 - MSVC STL `<atomic>`

[atomic · L1517-L1524](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L1517-L1524) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _TVal fetch_add(const _TVal _Operand, const memory_order _Order = memory_order_seq_cst) noexcept {
        // effectively sequential consistency
        _TVal _Temp{this->load()};
        while (!this->compare_exchange_strong(_Temp, _Temp + _Operand, _Order)) { // keep trying
        }

        return _Temp;
    }
```

这里的整数加法也依赖 CAS 失败时更新预期值。栈的额外难点在于循环还要解引用指针，因此要先证明旧对象仍然活着。宏和内部名字不影响这个重试逻辑。

## 三、注意事项

`Capacity` 限制整个批次成功申请的总次数，弹出不会补回配额。申请成功后暂停的线程暂时占用一个名额。两种原子操作都无锁时，重试失败意味着有其他修改取得进展，但单个竞争者没有公平性或固定步数保证。示例采用默认顺序一致序。

## 四、练习代码

- 0 - [让入栈失败时自动刷新新节点的后继，出栈成功时把栈顶推进到原后继。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/17-lock-free-stack/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/17-lock-free-stack/0.cpp`

```bash
d2x checker concurrency-17-lock-free-stack-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

本节沿用 C++11 CAS。继续比较[队列的哨兵](./18-lock-free-queue.md)、[节点复用与 ABA](./19-aba-reclamation.md)和[运行中回收](./20-hazard-pointers.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
