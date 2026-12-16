<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/03-thread-pool.html
[English]: ./03-thread-pool.html

# Build a thread pool for move-only tasks and varied results

Extend the [integer task pool](../concurrency/08-thread-pool.md) with C++17 `std::apply` on top of C++11 threads and futures. One queue accepts move-only closures and arguments and returns a typed `future<R>` to each submitter.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/packaged_task) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/03-thread-pool.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/03-thread-pool/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

The queue needs one element type. Jobs may write through a reference, return an owning pointer or throw. Separate the result from the entry point so workers can invoke every job without arguments.

## I. Basic usage and scenarios

**Submission.** Store decayed copies and move the callable and arguments into `apply` once. The inner `packaged_task<R()>` owns the result or exception. An outer `packaged_task<void()>` provides a uniform move-only interface. Obtain the future before transferring the inner task.

**Shutdown.** Check closure and enqueue under one lock. Closing rejects later work and wakes all workers. Exit only when closed and empty. Execute outside the lock. Join existing threads even if construction fails partway through.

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

**Trace the result**

A future gates the first job on the only worker. Three jobs must still be queued at close. After release, `failed.get()` recovers the exception and the worker continues to write 9. Destruction joins the worker and the final future still yields a pointer to 7. No timing assumptions are needed.

## II. Real-world case - MSVC STL `<future>`

[future · L1273-L1285](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L1273-L1285) (abridged, with internal macros and names from the repository snapshot).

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

`get_future` provides access to the shared state. `operator()` checks the state before invocation. The queue also ensures that just one worker removes each job once.

## III. Caveats

Stored values are invoked as rvalues. Use `std::ref` for borrowing and keep the referent alive. Rejection may occur after arguments have moved. Results must be suitable for `future` and references must outlive their use. The queue is unbounded. Close drains accepted work. Never destroy the pool from a worker or let every worker block on its own pool's children.

## IV. Practice

- 0 - [Implement the wait predicate, one-shot invocation, future retrieval and task transfer.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/03-thread-pool/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/03-thread-pool/0.cpp`

```bash
d2x checker projects-03-thread-pool-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++23 `std::move_only_function<void()>` could replace the outer wrapper to avoid its unused shared state. Add a [bounded queue](../concurrency/05-lock-based-queue.md) and wake blocked submitters at shutdown.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
