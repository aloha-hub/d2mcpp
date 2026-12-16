<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./18-lock-free-queue.html
[English]: ../en/concurrency/18-lock-free-queue.html

# 多生产者多消费者无锁队列 - Michael–Scott queue

以 C++11 原子指针实现原书第 7 章的多生产者、多消费者队列。这里按 [Michael 和 Scott 的算法](https://www.cs.rochester.edu/research/synchronization/pseudocode/queues.html)将链接新节点与推进尾指针分为两步，并把回收推迟到最后。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/18-lock-free-queue.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/18-lock-free-queue/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

[单生产者环形队列](./06-lock-free-spsc.md)的写下标只有一个写者。在这里，两个生产者可能都想接到同一个末节点后面。获胜者接好节点后即使暂停，其他线程也应能继续。

## 一、基础用法和场景

`head_` 总是指向哨兵，第一项在其 `next`。每个节点的 `next` 只能从空变为非空一次。

| 观察 | 动作 |
| --- | --- |
| 尾节点已有后继 | 帮忙把 `tail_` 向前推进，再重试。 |
| 尾节点没有后继 | CAS 把新节点接到末尾，入队在这里生效。 |
| 头尾相同且有后继 | 队尾滞后，消费者也能推进它。 |
| 头尾相同且没有后继 | 复核头指针后可以报告空。 |
| 头尾不同 | CAS 推进 `head_`。成功者取走新哨兵中原有的值。 |

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <future>
#include <vector>

class BatchQueue {
    struct Node {
        explicit Node(int v) : value(v) {}
        const int value;
        std::atomic<Node*> next{nullptr};
    };
    Node root_{0};
    std::atomic<Node*> head_{&root_}, tail_{&root_};
public:
    ~BatchQueue() {
        Node* p = root_.next.load();
        while (p) {
            Node* next = p->next.load();
            delete p;
            p = next;
        }
    }

    void push(int value) {
        Node* fresh = new Node(value);
        for (;;) {
            Node* t = tail_.load();
            Node* next = t->next.load();
            if (t != tail_.load()) continue;
            if (next) {
                tail_.compare_exchange_strong(t, next);
            } else if (t->next.compare_exchange_strong(next, fresh)) {
                tail_.compare_exchange_strong(t, fresh);
                return;
            }
        }
    }

    bool try_pop(int& value) {
        for (;;) {
            Node* h = head_.load();
            Node* t = tail_.load();
            Node* next = h->next.load();
            if (h != head_.load()) continue;
            if (h == t) {
                if (!next) return false;
                tail_.compare_exchange_strong(t, next);
            } else if (head_.compare_exchange_strong(h, next)) {
                value = next->value;
                return true;
            }
        }
    }
};

bool run_case() {
    BatchQueue q;
    int value = 0;
    if (q.try_pop(value)) return false;
    q.push(5);
    q.push(7);
    if (!q.try_pop(value) || value != 5 || !q.try_pop(value)
        || value != 7 || q.try_pop(value)) return false;

    auto produce = [&](int base) {
        for (int i = 0; i < 64; ++i) q.push(base + i);
    };
    auto drain = [&] {
        std::vector<int> out;
        int item;
        while (q.try_pop(item)) out.push_back(item);
        return out;
    };
    auto a = std::async(std::launch::async, produce, 0);
    auto b = std::async(std::launch::async, produce, 64);
    auto first = std::async(std::launch::async, drain);
    auto items = drain();
    a.get();
    b.get();
    auto rest = first.get();
    items.insert(items.end(), rest.begin(), rest.end());
    while (q.try_pop(value)) items.push_back(value);
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return true;
}

int main() { return !run_case(); }
```

**推演结果**

假设生产者把 5 接到初始哨兵后就暂停。此时头尾仍相同，消费者看到后继 5，先帮忙推进队尾，再重试出队。单线程检查验证 5、7 的顺序。并发阶段消费者可能暂时读到空，因此等生产者结束后再收尾，核对 128 项各一次。

## 二、真实案例 - MSVC STL `<atomic>`

[atomic · L2207-L2210](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L2207-L2210) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    bool compare_exchange_strong(
        _Ty& _Expected, const _Ty _Desired, const memory_order _Success, const memory_order _Failure) noexcept {
        return this->compare_exchange_strong(_Expected, _Desired, _Combine_cas_memory_orders(_Success, _Failure));
    }
```

这里可以看到 CAS 通过引用接收预期值。链表更新失败后要重读相关指针，不能直接把新观察的尾指针与此前的后继拼成一次更新。库内部的内存序合并不改变算法的条件判断。

## 三、注意事项

从初始哨兵保留完整链，所有线程结束后才析构。期间内存用量随累计入队次数增长，节点地址不会复用。假定指针原子操作无锁，链接算法提供系统级进展，单个线程仍可能饥饿。`new` 可能阻塞或抛异常，不能据此宣称整个 `push` 无锁。

## 四、练习代码

- 0 - [补全帮助推进尾指针、链接新节点和推进哨兵三处 CAS 的目标值。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/18-lock-free-queue/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/18-lock-free-queue/0.cpp`

```bash
d2x checker concurrency-18-lock-free-queue-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

本例只需 C++11。生产环境需要另外解决[地址复用](./19-aba-reclamation.md)和[安全回收](./20-hazard-pointers.md)，多指针遍历需要保护所有仍要访问的节点。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
