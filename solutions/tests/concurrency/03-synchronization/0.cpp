// Reference solution: src/concurrency/tests/03-synchronization/0.cpp
// license: Apache-2.0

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
        return changed_.wait_until(lock, deadline, [this] { return ready_; });
    }
};

bool run_case() {
    OneShot event;
    const auto past = std::chrono::steady_clock::now() - std::chrono::seconds(1);
    if (event.wait_until(past)) return false;
    event.signal(); // notification before waiting must still work
    if (!event.wait_until(past)) return false;
    auto result = std::async(std::launch::async, []() -> int {
        throw std::runtime_error("task failure");
    });
    result.wait(); // readiness does not retrieve/rethrow the exception
    try { (void)result.get(); }
    catch (const std::runtime_error&) { return !result.valid(); }
    return false;
}

int main() {
    d2x::check(run_case(), "Condition variables, futures, and deadlines");
    return 0;
}
