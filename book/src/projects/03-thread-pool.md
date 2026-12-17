<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./03-thread-pool.html
[English]: ../en/projects/03-thread-pool.html

# 通用线程池 - 移动任务与异构返回值

从[整数任务线程池](../concurrency/08-thread-pool.md)出发，保留 C++11 的线程和 future，加入 C++17 的 `std::apply`。同一队列现在能接收只可移动的闭包和参数，并向每位提交者返回对应的 `future<R>`。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/packaged_task) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/03-thread-pool.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/03-thread-pool/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

队列只有一种元素类型，任务却可能写入引用、产生独占指针或抛异常。先分离任务的结果和执行入口，就能让工作线程统一执行无参任务。

## 一、基础用法和场景

**提交路径。** 按衰变类型保存函数和参数，执行一次时把两者移入 `apply`。内层 `packaged_task<R()>` 负责结果或异常，外层 `packaged_task<void()>` 提供统一的可移动入口。先取 future 再转移内层任务。

**退出路径。** 在同一把锁下判断关闭并入队。`close` 拒绝后续请求并唤醒所有人。只有关闭且队列空时才能退出。任务在锁外执行，构造中途失败也要回收已经创建的线程。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

class Pool {
    using Job = std::packaged_task<void()>;
    std::mutex mutex;
    std::condition_variable ready;
    std::queue<Job> jobs;
    bool closed = false;
    std::vector<std::thread> threads;

    void work() {
        for (;;) {
            Job job;
            {
                std::unique_lock lock(mutex);
                ready.wait(lock, [&] { return closed || !jobs.empty(); });
                if (jobs.empty()) return;
                job = std::move(jobs.front());
                jobs.pop();
            }
            job();
        }
    }
    void join() {
        for (auto& t : threads) t.join();
    }
public:
    explicit Pool(unsigned n) {
        if (!n) throw std::invalid_argument("no workers");
        threads.reserve(n);
        try {
            for (unsigned i = 0; i < n; ++i)
                threads.emplace_back([this] { work(); });
        } catch (...) {
            close();
            join();
            throw;
        }
    }
    ~Pool() { close(); join(); }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        ready.notify_all();
    }

    template<class F, class... A>
    auto submit(F&& f, A&&... args) {
        using R = std::invoke_result_t<std::decay_t<F>, std::decay_t<A>...>;
        auto call = [fn = std::forward<F>(f),
                     values = std::tuple<std::decay_t<A>...>(std::forward<A>(args)...)]
                    () mutable -> R {
            return std::apply(std::move(fn), std::move(values));
        };
        std::packaged_task<R()> task(std::move(call));
        auto result = task.get_future();
        Job job([t = std::move(task)]() mutable { t(); });
        {
            std::lock_guard lock(mutex);
            if (closed) throw std::runtime_error("pool closed");
            jobs.push(std::move(job));
        }
        ready.notify_one();
        return result;
    }
};

bool run_case() {
    try { Pool invalid(0); return false; }
    catch (const std::invalid_argument&) {}

    int written = 0;
    std::future<std::unique_ptr<int>> drained;
    bool rejected = false, delivered = false;
    {
        Pool pool(1);
        std::promise<void> release;
        auto wait = pool.submit([gate = release.get_future()] { gate.wait(); });
        auto failed = pool.submit([]() -> int { throw std::domain_error("bad input"); });
        auto write = pool.submit([](int& out) { out = 9; }, std::ref(written));
        drained = pool.submit([x = std::make_unique<int>(4)](std::unique_ptr<int> y) {
            *y += *x;
            return y;
        }, std::make_unique<int>(3));
        pool.close();
        pool.close();
        release.set_value();
        try { (void)pool.submit([] {}); }
        catch (const std::runtime_error&) { rejected = true; }
        wait.get();
        try { (void)failed.get(); }
        catch (const std::domain_error&) { delivered = true; }
        write.get();
    }
    auto answer = drained.get();
    return rejected && delivered && written == 9 && answer && *answer == 7;
}

int main() { return !run_case(); }
```

**推演结果**

单工作线程被第一个任务的 future 拦住，关闭时后面三项都尚未执行。放行后异常由 `failed.get()` 取回，工作线程继续写入 9。析构等待排空，最后仍能取回持有 7 的指针。没有依赖休眠时间。

## 二、真实案例 - MSVC STL `<future>`

[future · L1273-L1285](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L1273-L1285) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _NODISCARD_GET_FUTURE future<_Ret> get_future() {
        return future<_Ret>(_From_raw_state_tag{}, _MyPromise._Get_state_for_future());
    }

    void operator()(_ArgTypes... _Args) {
        if (_MyPromise._Is_ready()) {
            _Throw_future_error2(future_errc::promise_already_satisfied);
        }

        _MyStateManagerType& _State = _MyPromise._Get_state_for_set();
        _MyStateType* _Ptr          = static_cast<_MyStateType*>(_State._Ptr());
        _Ptr->_Call_immediate(_STD forward<_ArgTypes>(_Args)...);
    }
```

`get_future` 返回对共享状态的访问权。`operator()` 检查状态再执行一次。我们的队列也只允许每个任务被一个工作线程取走一次。

## 三、注意事项

按值保存后按右值调用，借用需用 `std::ref` 并保证寿命。被拒绝前参数可能已被移动。结果要能存入 `future`，引用结果须指向长寿命对象。队列无界，关闭不取消任务。禁止工作线程销毁本池，或占满线程再等待同池子任务。

## 进阶实验 · 取消任务时，谁负责唤醒 future？

上面的 `close` 会排空队列。如果用户撤销了整批计算，我们还可以约定只取消未领取的工作。把调度器中的队列单独拿出来，让测试先替工作线程领取两项，再触发取消，最后才启动线程执行。这样能稳定重现“已经出队，还没开始”这个很短的时间窗口。

| 取消时的状态 | 谁拥有任务 | 调用者观察到的结果 |
|---|---|---|
| 已领取 | 工作线程的局部变量或待交付的句柄 | 原任务的值或异常 |
| 仍排队 | 取消函数移出的链表 | `future_error`，错误码为 `broken_promise` |
| 取消后才提交 | 拒绝提交 | `submit` 同步抛出异常 |

### 划定取消边界

`claim` 与 `cancel_pending` 争用同一把锁。先拿走任务就有权执行，即便还没调用它。取消先拿到锁时，先关闭入口，再通过 `splice` 将整条链表转交局部变量。离开锁后再销毁任务，这样捕获对象的析构函数不会占着队列锁运行。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <chrono>
#include <future>
#include <list>
#include <mutex>
#include <stdexcept>
#include <utility>

class Pending {
    using Job = std::packaged_task<int()>;
    std::mutex mutex;
    std::list<Job> jobs;
    bool closed = false;
public:
    std::future<int> submit(Job job) {
        auto result = job.get_future();
        std::lock_guard lock(mutex);
        if (closed) throw std::logic_error("closed");
        jobs.push_back(std::move(job));
        return result;
    }

    Job claim() {
        std::lock_guard lock(mutex);
        if (jobs.empty()) return {};
        auto job = std::move(jobs.front());
        jobs.pop_front();
        return job;
    }

    void cancel_pending() {
        std::list<Job> discarded;
        {
            std::lock_guard lock(mutex);
            closed = true;
            discarded.splice(discarded.end(), jobs);
        }
        // Abandon pending shared states outside the critical section.
    }
};

bool run_case() {
    using Job = std::packaged_task<int()>;
    Pending queue;
    auto failed = queue.submit(Job([]() -> int { throw std::domain_error("task"); }));
    auto result = queue.submit(Job([] { return 42; }));
    bool ran = false;
    auto lost = queue.submit(Job([&] { ran = true; return 0; }));
    auto first = queue.claim();
    auto second = queue.claim();
    if (!first.valid() || !second.valid()) return false;

    queue.cancel_pending();
    queue.cancel_pending();
    if (queue.claim().valid() || lost.wait_for(std::chrono::seconds{0}) != std::future_status::ready)
        return false;
    try { (void)lost.get(); return false; }
    catch (const std::future_error& e) {
        if (e.code() != std::future_errc::broken_promise) return false;
    }
    try { (void)queue.submit(Job([] { return 1; })); return false; }
    catch (const std::logic_error&) {}

    if (result.wait_for(std::chrono::seconds{0}) != std::future_status::timeout) return false;
    auto worker = std::async(std::launch::async,
        [a = std::move(first), b = std::move(second)]() mutable { a(); b(); });
    worker.get();
    try { (void)failed.get(); }
    catch (const std::domain_error&) { return result.get() == 42 && !ran; }
    return false;
}

int main() { return !run_case(); }
```

**逐个核对共享状态。** 第三项被销毁时还未执行，关联的 future 会就绪。`wait_for(std::chrono::seconds{0})` 只查询当前状态，随后用 `get` 核对具体错误码。第二项仍在局部变量里，直到启动工作线程才产生 42。第一项抛出的异常由任务包装器保存，所以同一线程仍能继续执行第二项。

这里的 `claim` 是非阻塞操作。接回上面的等待循环时，取消后还得广播唤醒空闲线程，并等待已领取的工作结束。`broken_promise` 也可能来自意外丢失的任务。如果调用者要区分主动取消与程序错误，就应显式传递取消结果。

## 四、练习代码

- 0 - [实现等待谓词、一次性调用、提取 future 和移动任务。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/03-thread-pool/0.cpp)
- 1 - [转移已领取任务，锁内摘下待取消队列，在 future 上识别被放弃的结果。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/03-thread-pool/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/03-thread-pool/0.cpp`

```bash
d2x checker projects-03-thread-pool-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++23 可用 `std::move_only_function<void()>` 替代外层任务，省去一个不读取的共享状态。扩展题是加上[有界队列](../concurrency/05-lock-based-queue.md)的容量策略，关闭时也唤醒提交者。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
