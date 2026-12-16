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

## 四、练习代码

- 0 - [持锁保存停止状态，唤醒全部等待者并处理晚到的等待。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/15-cooperative-stop/0.cpp)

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
