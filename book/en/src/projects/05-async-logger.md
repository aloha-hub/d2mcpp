<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/05-async-logger.html
[English]: ./05-async-logger.html

# Build an asynchronous logger with bounded batches and backpressure

Use C++11 condition variables and C++17 lock type deduction to separate producers from the output thread. A full queue can block callers or return `full` immediately. A single consumer delivers batches in enqueue order.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/condition_variable/wait) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/05-async-logger.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/05-async-logger/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Slow output under the queue lock would stall producers. Unbounded acceptance during a stall can exhaust memory. Choose a queue capacity and a way to report saturation.

## I. Basic usage and scenarios

**Two sets of waiters.** The consumer waits for data and producers wait for space. Closing releases both. Swap all pending records into a local batch, unlock, wake producers and call the sink. Clear the local batch before the next iteration.

**Two shutdown steps.** `close` stops acceptance. The owner calls `finish` to join and observe output errors. Normal shutdown drains accepted records. A throwing sink stops processing and can lose remaining records.

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using Batch = std::vector<std::string>;
enum class Status { accepted, full, closed };

class Logger {
    const std::size_t limit;
    std::function<void(const Batch&)> sink;
    std::mutex mutex;
    std::condition_variable data, space;
    Batch pending;
    bool closed = false;
    std::exception_ptr failure;
    std::thread worker;

    void run() {
        Batch batch;
        for (;;) {
            {
                std::unique_lock lock(mutex);
                data.wait(lock, [&] { return closed || !pending.empty(); });
                if (pending.empty()) return;
                batch.swap(pending);
            }
            space.notify_all();
            try {
                sink(batch);
            } catch (...) {
                failure = std::current_exception();
                close();
                return;
            }
            batch.clear();
        }
    }
public:
    Logger(std::size_t n, std::function<void(const Batch&)> output)
        : limit(n), sink(std::move(output)) {
        if (!n) throw std::invalid_argument("zero capacity");
        worker = std::thread([this] { run(); });
    }
    Status log(std::string line, bool wait = true) {
        {
            std::unique_lock lock(mutex);
            if (wait)
                space.wait(lock, [&] { return closed || pending.size() < limit; });
            if (closed) return Status::closed;
            if (pending.size() == limit) return Status::full;
            pending.push_back(std::move(line));
        }
        data.notify_one();
        return Status::accepted;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        data.notify_all();
        space.notify_all();
    }
    void finish() {
        close();
        if (worker.joinable()) worker.join();
        if (failure) std::rethrow_exception(failure);
    }
    ~Logger() {
        close();
        if (worker.joinable()) worker.join();
    }
};

bool run_case() {
    std::vector<Batch> batches;
    std::promise<void> entered, release;
    auto gate = release.get_future();
    Logger logger(2, [&](const Batch& batch) {
        if (batches.empty()) {
            entered.set_value();
            gate.wait();
        }
        batches.push_back(batch);
    });
    struct ReleaseGate {
        std::promise<void>& signal;
        ~ReleaseGate() { signal.set_value(); }
    };
    {
        ReleaseGate guard{release};
        if (logger.log("A") != Status::accepted) return false;
        entered.get_future().wait();
        if (logger.log("B") != Status::accepted || logger.log("C") != Status::accepted
            || logger.log("D", false) != Status::full) return false;
        auto waiting = std::async(std::launch::async, [&] { return logger.log("E"); });
        logger.close();
        if (waiting.get() != Status::closed || logger.log("F") != Status::closed)
            return false;
    }
    logger.finish();
    if (batches != std::vector<Batch>{{"A"}, {"B", "C"}})
        return false;

    Logger broken(1, [](const Batch&) { throw std::runtime_error("write failed"); });
    broken.log("X");
    try { broken.finish(); }
    catch (const std::runtime_error&) { return broken.log("Y") == Status::closed; }
    return false;
}

int main() { return !run_case(); }
```

**Trace the result**

Hold the sink after it receives A. This leaves exactly two slots for B and C. Nonblocking D reports `full` and the blocking call E and late call F both report `closed`. Releasing the gate produces two batches, A followed by B and C. A second sink throws and `finish` reports its failure to the owner.

## II. Real-world case - MSVC STL `<vector>`

[vector · L1832-L1837](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/vector#L1832-L1837) (abridged, with internal macros and names from the repository snapshot).

```cpp
    _CONSTEXPR20 void swap(vector& _Right) noexcept /* strengthened */ {
        if (this != _STD addressof(_Right)) {
            _Pocs(_Getal(), _Right._Getal());
            _Mypair._Myval2._Swap_val(_Right._Mypair._Myval2);
        }
    }
```

`vector::swap` exchanges internal state. Both batches use the default allocator, so exchanging them avoids per-string copies and keeps handoff time under the lock independent of batch length.

## III. Caveats

Capacity counts queued records. A second batch may be in flight. String sizes and copies held by blocked callers need separate budgets. The sink must not retain a batch reference, make a blocking call back into this logger or join itself. End external calls before destruction. The destructor only waits. Call `finish` explicitly to observe errors.

## Advanced lab · Implement flush with a queue marker

The queue can be empty while the consumer is still writing the first line of a batch it just took. A caller wants confirmation for all records so far while keeping the logger open. Represent each `flush` by a marker carrying a `promise<void>` in the same FIFO as ordinary records. When the consumer reaches it, the outcome of every preceding write is known.

### Advance the head by hand

For precise observation, one thread alternates between producer and consumer roles. Each `step` takes one item. After a write fails, remember the first exception, skip subsequent text and keep processing every marker.

| Item removed | Output so far | Future resolved on this step |
|---|---|---|
| Marker for an empty prefix | Empty | empty succeeds |
| A | A | None |
| First marker | A | first succeeds |
| B throws during write | A | None |
| Second marker | A | second receives the exception |
| C and the third marker in two steps | A | third receives the same exception |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <chrono>
#include <exception>
#include <future>
#include <queue>
#include <string>
#include <utility>
#include <variant>

struct WriteError {};
class Stream {
    using Marker = std::promise<void>;
    using Item = std::variant<std::string, Marker>;
    std::queue<Item> items;
    std::exception_ptr failure;
public:
    void log(std::string s) { items.emplace(std::move(s)); }

    std::future<void> flush() {
        Marker ack;
        auto result = ack.get_future();
        items.emplace(std::move(ack));
        return result;
    }

    template<class Sink>
    bool step(Sink& write) {  // process one item in FIFO order
        if (items.empty()) return false;
        auto item = std::move(items.front());
        items.pop();
        if (auto ack = std::get_if<Marker>(&item)) {
            if (failure) ack->set_exception(failure);
            else ack->set_value();
        } else if (!failure) {
            try { write(std::get<std::string>(item)); }
            catch (...) { failure = std::current_exception(); }
        }
        return true;
    }
};

bool run_case() {
    auto ready = [](std::future<void>& f) {
        return f.wait_for(std::chrono::seconds{0}) == std::future_status::ready;
    };
    std::string output;
    auto write = [&](const std::string& line) {
        if (line == "B") throw WriteError{};
        output += line;
    };
    Stream stream;
    auto empty = stream.flush();
    stream.log("A");
    auto first = stream.flush();
    stream.log("B");
    auto second = stream.flush();
    stream.log("C");
    auto third = stream.flush();

    if (!stream.step(write) || !ready(empty) || !output.empty()) return false;
    empty.get();
    if (!stream.step(write) || output != "A" || ready(first)) return false;
    if (!stream.step(write) || !ready(first) || ready(second)) return false;
    while (stream.step(write)) {}
    first.get();  // B failed later
    auto failed = [&](std::future<void>& f) {
        if (!ready(f)) return false;
        try { f.get(); }
        catch (const WriteError&) { return true; }
        return false;
    };
    return failed(second) && failed(third) && output == "A";
}

int main() { return !run_case(); }
```

**Why delay `first.get()`?** Retrieving the first result after B failed must still succeed. One global last-error variable consulted by callers could let a later failure overwrite an earlier success. Exiting at B would also deprive pending markers of the original write exception.

In the threaded logger, enqueue markers and records under the same lock. At a marker, finish the preceding batch and wait for the output function to return before acknowledging it. On failure, close admission and resolve every outstanding marker. Success here means that the output function returned normally. If the destination buffers data, include its own flush operation in the acknowledgement condition.

## IV. Practice

- 0 - [Exchange the batch, implement the space predicate and wake all producers on close.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/05-async-logger/0.cpp)
- 1 - [Give each marker its own future and acknowledge it in FIFO order with success or the first write exception.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/05-async-logger/1.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/05-async-logger/0.cpp`

```bash
d2x checker projects-05-async-logger-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review the [bounded queue](../concurrency/05-lock-based-queue.md). Add a deadline with C++11 `wait_until` and distinguish timeout, closure and success.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
