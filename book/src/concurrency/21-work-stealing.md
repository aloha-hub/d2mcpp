<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./21-work-stealing.html
[English]: ../en/concurrency/21-work-stealing.html

# 双端队列与工作窃取 - work stealing

原书第 9 章讨论如何分散调度压力。用 C++11 线程、互斥量和两个双端队列，让空闲工作线程主动接手另一个队列里的任务。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/deque) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/21-work-stealing.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/21-work-stealing/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

如果任务全在 0 号队列，1 号线程只检查自己的队列就会退出。让它尝试另一端，能在任务分布不均时利用闲置线程。

## 一、基础用法和场景

每个工作线程从自己队列的尾部取最近加入的任务，本地为空时从对方头部取最早加入的任务。一次只锁一个队列，检查、移走和删除在同一个临界区内完成。`claim` 返回后再执行任务，避免持锁调用用户代码。

初始队列 `[0, 1, …, 63]` 的两端分别是窃取端和本地端。这里的两个编号限定为 0 和 1，因此 `1 - owner` 恰好是对方编号。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <array>
#include <cstddef>
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <utility>
#include <vector>

using Task = std::function<int()>;

class WorkQueues {
    struct Lane {
        std::mutex mutex;
        std::deque<Task> tasks;
    };
    std::array<Lane, 2> lanes_;

    Task take(std::size_t i, bool local) {
        auto& lane = lanes_.at(i);
        std::lock_guard<std::mutex> lock(lane.mutex);
        auto& q = lane.tasks;
        if (q.empty()) return {};
        Task job = std::move(local ? q.back() : q.front());
        if (local) q.pop_back();
        else q.pop_front();
        return job;
    }
public:
    void submit(std::size_t owner, Task task) {
        auto& lane = lanes_.at(owner);
        std::lock_guard<std::mutex> lock(lane.mutex);
        lane.tasks.push_back(std::move(task));
    }

    Task claim(std::size_t owner) {
        Task job = take(owner, true);
        if (!job) job = take(1 - owner, false);
        return job;
    }

    std::vector<int> drain(std::size_t owner) {
        std::vector<int> output;
        while (Task job = claim(owner)) output.push_back(job());
        return output;
    }
};

bool run_case() {
    WorkQueues queues;
    for (int id = 0; id < 64; ++id)
        queues.submit(0, [id] { return id; });
    auto local = queues.claim(0);
    if (!local || local() != 63) return false;
    auto thief = std::async(std::launch::async, [&] {
        Task job = queues.claim(1);
        return job ? job() : -1;
    });
    if (thief.get() != 0) return false;

    for (int id = 64; id < 70; ++id)
        queues.submit(1, [id] { return id; });
    auto worker = std::async(std::launch::async, [&] { return queues.drain(1); });
    auto outputs = queues.drain(0);
    auto other = worker.get();
    outputs.insert(outputs.end(), other.begin(), other.end());
    outputs.push_back(0);
    outputs.push_back(63);
    std::sort(outputs.begin(), outputs.end());
    if (outputs.size() != 70) return false;
    for (int i = 0; i < 70; ++i) if (outputs[i] != i) return false;
    return !queues.claim(0) && !queues.claim(1);
}

int main() { return !run_case(); }
```

**推演结果**

先让队列 0 的所有者拿到 63。队列 1 仍为空，另一个线程必须窃取 0。再向队列 1 放入 6 个任务，两线程同时排空，合并两个局部结果和先前两项，核对 0 到 69 各出现一次。测试不假设线程负载均衡。

## 二、真实案例 - MSVC STL `<execution>`

[execution · L735-L743](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L735-L743) （有删节，宏和内部名称沿用仓库快照）。

```cpp
            --_Idx;
            if (_Idx == _Id) {
                return _Steal_result::_Abort;
            }

            if (_Team->_Queues[_Idx]._Steal(_Val)) {
                return _Steal_result::_Success;
            }
        }
```

标准库的并行算法也会遍历其他队列并尝试窃取。`_Abort` 表示这一轮尝试没有拿到任务，调用者另行判断任务组是否完成。这里借鉴调度方式，队列操作使用普通互斥量。

## 三、注意事项

示例只接收非空且正常返回的任务，排空阶段没有新提交。这时所有队列只会缩小，两个线程都结束后才能认为任务全部执行完。若任务会再提交子任务，需要跟踪排队及运行中的工作，并设计唤醒与关闭协议。锁竞争和任务迁移也有成本。

## 四、练习代码

- 0 - [实现本地从尾部取、窃取从头部取，并从对应的同一端删除任务。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/21-work-stealing/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/21-work-stealing/0.cpp`

```bash
d2x checker concurrency-21-work-stealing-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 已足以演示这项调度策略。对照[线程池](./08-thread-pool.md)的生命周期，再看[并行排序](./22-parallel-sort.md)如何限制并行度。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
