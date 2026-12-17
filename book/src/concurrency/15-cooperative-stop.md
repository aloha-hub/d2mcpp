<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./15-cooperative-stop.html
[English]: ../en/concurrency/15-cooperative-stop.html

# 协作取消 - 让等待者退出

并发书第 9 章讨论可中断工作。用 C++11 互斥量与条件变量做一个单向停止门，明确请求停止、唤醒和等待结束各自的职责。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable/wait) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/15-cooperative-stop.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/15-cooperative-stop/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

单独把标志置位不会唤醒阻塞中的线程。只发送通知又可能早于等待。必须把停止请求保存成状态，并让所有可能阻塞的路径能够观察到它。

## 一、基础用法和场景

请求者在锁内写状态，释放锁后通知所有等待者。等待者用同一把锁检查谓词，若为假，等待操作会原子地释放锁并进入等待。被唤醒后重新持锁复查。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <condition_variable>
#include <mutex>
#include <future>

template<class Signal>
void wake_waiters(Signal& signal) {
    signal.notify_all();
}

struct WakeProbe {
    bool all = false;
    void notify_all() { all = true; }
    void notify_one() { all = false; }
};

class StopGate {
    std::mutex m;
    std::condition_variable cv;
    bool stopped = false;
public:
    void request() {
        {
            std::lock_guard<std::mutex> lock(m);
            stopped = true;
        }
        wake_waiters(cv);
    }
    bool wait() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return stopped; });
        return stopped;
    }
};

bool run_case() {
    WakeProbe probe;
    wake_waiters(probe);
    if (!probe.all) return false;
    StopGate gate;
    auto worker = std::async(std::launch::async, [&] { return gate.wait(); });
    gate.request();
    gate.request();
    return worker.get() && gate.wait();
}

int main() { return !run_case(); }
```

**验收**　替身 `WakeProbe` 记录选择了哪种通知，先确认广播，再用真实条件变量检查早到与晚到的停止请求。仅启动一个等待者无法区分单次唤醒与广播，单靠调度观察也可能漏检。

**推演结果**

后台线程可能先阻塞，也可能在请求之后才运行。两次请求都把状态保持为真，最后一次同步等待刻意晚到，也能直接返回。`get()` 之后才能确定后台调用完成。

## 二、真实案例 - MSVC STL `<condition_variable>`

[condition_variable · L88-L90](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/condition_variable#L88-L90) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        while (!static_cast<bool>(_Pred())) {
            wait(_Lck);
        }
```

这里摘取 `condition_variable_any` 的谓词循环。每次唤醒都重新检查条件，虚假唤醒只会让循环多执行一次。

## 三、注意事项

真实工作循环常等待 `stopped || !queue.empty()`。立即丢弃还是排空已接收任务，取决于醒来后先检查哪一项。取消不能强行打断任意阻塞 I/O，对外部操作还要提供超时或专用取消入口。

## 进阶实验 · 停止请求与分块结果提交

索引器按块生成摘要。关闭页面后，希望调用 `request()` 返回时，结果列表就固定下来。若只在每轮开始检查一次，已经开始的计算仍可能在关闭后追加结果。为此把计算和提交拆开，计算使用局部临时值，提交与停止共用一把锁。

| 停止请求在锁内生效的时刻 | 会调用计算函数吗 | 处理结果 |
| --- | --- | --- |
| 第一次检查之前 | 否 | `skipped` |
| 第一次检查之后、提交之前 | 会，甚至可能尚未开始 | `discarded` |
| 提交之后 | 已完成 | `committed`，已提交的结果保留 |

先固定中间这条最容易漏测的路径。在计算函数中启动另一个线程请求停止，等它完成才返回 5。若持锁调用计算函数，工作线程等待停止线程，停止线程又在等同一把锁。两个临界区的边界要保留。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <future>
#include <mutex>
#include <vector>

enum class Step { skipped, discarded, committed };

class ChunkLog {
    std::mutex mutex_;
    bool stopped_ = false;
    std::vector<int> results_;
public:
    bool request() {
        std::lock_guard<std::mutex> lock(mutex_);
        const bool first = !stopped_;
        stopped_ = true;
        return first;
    }

    template<class Compute>
    Step process(Compute compute) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopped_) return Step::skipped;
        }
        const int local = compute();
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_) return Step::discarded;
        results_.push_back(local);
        return Step::committed;
    }

    std::vector<int> snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        return results_;
    }
};

bool run_case() {
    ChunkLog log;
    if (log.process([] { return 3; }) != Step::committed) return false;
    bool first = false;
    auto middle = log.process([&] {
        auto stop = std::async(std::launch::async, [&] { return log.request(); });
        first = stop.get();
        return 5;
    });
    int calls = 0;
    auto late = log.process([&] { ++calls; return 7; });
    if (!first || log.request() || middle != Step::discarded ||
        late != Step::skipped || calls != 0 || log.snapshot() != std::vector<int>{3})
        return false;

    ChunkLog race;
    auto worker = std::async(std::launch::async, [&] {
        return race.process([] { return 11; });
    });
    race.request();
    auto at_stop = race.snapshot();
    Step outcome = worker.get();
    return race.snapshot() == at_stop &&
           (outcome == Step::committed ? at_stop == std::vector<int>{11}
                                       : at_stop.empty());
}

int main() { return !run_case(); }
```

**按记录排查。** 若列表中出现 5，检查第二次判断和 `push_back` 是否处于同一个临界区。若 `calls` 非零，说明晚到的工作仍在做无用计算。最后一次竞争允许三种结果，只要求停止返回后的快照不再变化，并与工作线程的返回值一致。

这里假定计算正常返回。丢弃局部值无法撤销计算中已经发出的网络请求，副作用需要单独设计提交协议。`request()` 也没有等待计算结束，必须在销毁日志或回调引用的对象之前等所有工作线程退出。

## 四、练习代码

- 0 - [持锁保存停止状态，唤醒全部等待者并处理晚到的等待。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/15-cooperative-stop/0.cpp)
- 1 - [识别首次停止请求，区分未处理、丢弃和已提交的分块。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/15-cooperative-stop/1.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/15-cooperative-stop/0.cpp`

```bash
d2x checker concurrency-15-cooperative-stop-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++20 的 `jthread` 和 `stop_token` 提供标准协作取消机制。比较[线程池的排空策略](./08-thread-pool.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
