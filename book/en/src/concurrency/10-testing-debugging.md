# Testing logical races and debugging

[中文](../../concurrency/10-testing-debugging.html)

> [Concurrency module](./00-overview.md) · Book chapter 11 · Example minimum C++11; course exercises use C++23.

Book chapter 11: race freedom and operation-level correctness are distinct. Read and write individually lock the counter, but their composition loses an update. Promises deterministically arrange an old snapshot, the caller's update, and the stale write. Expecting one confirms reproduction of the logical bug; the combined increment operation then produces 2000.

Use synchronization to control test order instead of sleeps. Cover empty/full states, wraparound, multiple users, close, drain, and exceptions. ThreadSanitizer can find many executed data races, not every logical race or reclamation error. AddressSanitizer helps with lifetime and bounds; build it separately. Passing repeated runs does not prove every schedule correct.

Documentation examples use standard headers and can be compiled as standalone programs with a supported compiler and -pthread -g -O1 -fsanitize=thread. Course exercises use modules and need the project's module build configuration. Tool availability depends on host runtime; ordinary checks are not sanitizer evidence.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <thread>
#include <future>

class Counter {
    std::mutex mutex_;
    int value_ = 0;
public:
    int read() {
        std::lock_guard<std::mutex> lock(mutex_);
        return value_;
    }
    void write(int value) {
        std::lock_guard<std::mutex> lock(mutex_);
        value_ = value;
    }
    void increment() {
        std::lock_guard<std::mutex> lock(mutex_);
        ++value_;
    }
};

bool run_case() {
    Counter split;
    std::promise<void> snapshot_ready, allow_write;
    auto ready = snapshot_ready.get_future();
    auto proceed = allow_write.get_future();
    std::thread worker([&] {
        const int snapshot = split.read();
        snapshot_ready.set_value();
        proceed.wait();
        split.write(snapshot + 1);
    });
    ready.wait();
    split.write(split.read() + 1);
    allow_write.set_value();
    worker.join();
    if (split.read() != 1) return false; // deterministic lost update, no data race

    Counter combined;
    std::thread other([&] {
        for (int i = 0; i < 1000; ++i) combined.increment();
    });
    for (int i = 0; i < 1000; ++i) combined.increment();
    other.join();
    return combined.read() == 2000;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/10-testing-debugging/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 10-testing-debugging
d2x checker concurrency-10-testing-debugging-0
mcpp test -p solutions concurrency/10-testing-debugging
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
