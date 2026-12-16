// d2mcpp | concurrency | 03-synchronization | Condition variables, futures, and deadlines
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/03-synchronization.md
// Check: d2x checker concurrency-03-synchronization-0
// Book: C++ Concurrency in Action, Second Edition, chapter 4.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

class OneShot {
    std::mutex mutex_;
    std::condition_variable changed_;
    bool ready_ = false;
public:
    void signal() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            ready_ = true;
        }
        changed_.notify_all();
    }
    bool wait_until(std::chrono::steady_clock::time_point deadline) {
        std::unique_lock<std::mutex> lock(mutex_);
        return changed_.wait_until(lock, deadline, D2X_YOUR_ANSWER);
    }
};

bool run_case() {
    OneShot event;
    const auto past = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    if (event.wait_until(past)) return false;
    event.signal(); // notification before waiting must still work
    if (!event.wait_until(past)) return false;
    auto result = std::async(D2X_YOUR_ANSWER, []() -> int {
        throw std::runtime_error("task failure");
    });
    result.wait(); // readiness does not retrieve/rethrow the exception
    try { (void)result.get(); }
    catch (const std::runtime_error&) { return !result.valid(); }
    return false;
}

int main() {
    d2x::check(run_case(), "Condition variables, futures, and deadlines");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
