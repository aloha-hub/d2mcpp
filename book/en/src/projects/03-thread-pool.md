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

## Advanced lab · Who wakes the future when work is cancelled?

The original `close` drains the queue. A user retracting a batch may want to cancel only unclaimed work. Isolate the scheduler queue and let the test claim two jobs on behalf of a worker, cancel the rest, then launch the worker. This reproduces the brief interval between dequeue and execution every time.

| State at cancellation | Who owns the job | Observable outcome |
|---|---|---|
| Claimed | Worker or a handle awaiting dispatch | Original value or exception |
| Still queued | Local list in the cancellation function | `future_error` with `broken_promise` |
| Submitted after cancellation | Submission rejected | Synchronous exception from `submit` |

### Locate the cancellation boundary

`claim` and `cancel_pending` compete for the same mutex. A claimed job retains the right to execute even before invocation. If cancellation wins, it closes admission and uses `splice` to transfer the list to a local variable. Destroying jobs after unlocking keeps destructors of captured objects outside the queue lock.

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

**Check each shared state.** Destroying the uninvoked third task makes its future ready. `wait_for(std::chrono::seconds{0})` only queries the current state, then `get` reveals the specific error code. The second task is still held locally and produces 42 only after worker launch. The first task stores its exception in its shared state, allowing that same worker to execute the second task.

Here `claim` is nonblocking. In the original wait loop cancellation must also wake idle workers, and the owner must wait for claimed jobs to finish. Accidental task loss can also produce `broken_promise`. Use an explicit cancellation result if callers need to distinguish the two causes.

## IV. Practice

- 0 - [Implement the wait predicate, one-shot invocation, future retrieval and task transfer.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/03-thread-pool/0.cpp)
- 1 - [Move claimed jobs, detach the cancelled queue under lock and identify abandoned results through futures.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/03-thread-pool/1.cpp)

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
