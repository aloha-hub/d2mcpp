# Thread ownership and lifetime

[中文](../../concurrency/01-thread-management.html)

> [Concurrency module](./00-overview.md) · Book chapter 2 · Example minimum C++11; course exercises use C++23.

Book chapter 2: a joinable thread still owns an execution even after its function finishes. Destroying a joinable `std::thread` terminates the process. Move assignment into a joinable target does the same.

Thread arguments are stored by value after decay. `std::ref` requests reference semantics without extending lifetime. Here the result outlives its joining owner; an exception in the caller still waits for completion. This deliberately small owner is neither copyable nor movable.

The owner must not join itself or hold a lock needed by its worker. Exceptions escaping a worker terminate the program; catch them inside that worker or use futures. C++20 `jthread` requests cooperative stopping and joins on destruction; a task must observe cancellation, and an ordinary condition variable does not wake merely because stopping was requested. Detach requires a separate lifetime and completion protocol.

## Runnable example

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <thread>
#include <functional>
#include <stdexcept>
#include <utility>

class JoiningThread {
    std::thread thread_;
public:
    explicit JoiningThread(std::thread thread) : thread_(std::move(thread)) {}
    ~JoiningThread() {
        if (thread_.joinable()) thread_.join();
    }
    JoiningThread(const JoiningThread&) = delete;
    JoiningThread& operator=(const JoiningThread&) = delete;
};

void write_result(int& result) { result = 42; }

bool run_case() {
    int result = 0; // outlives the joining owner
    try {
        JoiningThread owner(std::thread(write_result, std::ref(result)));
        throw std::runtime_error("leave scope");
    } catch (const std::runtime_error&) {}
    return result == 42;
}

int main() { return !run_case(); }
```

## Exercise

Fill in `D2X_YOUR_ANSWER` in [exercise 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/concurrency/tests/01-thread-management/0.cpp), then remove `d2x::wait()` after reviewing the checks.

```bash
mcpp test -p src/en/concurrency 01-thread-management
d2x checker concurrency-01-thread-management-0
mcpp test -p solutions concurrency/01-thread-management
```

[Environment setup](../base/chapter_1.md) · [Module roadmap](./00-overview.md)
