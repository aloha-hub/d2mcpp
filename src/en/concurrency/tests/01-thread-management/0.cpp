// d2mcpp | concurrency | 01-thread-management | Thread ownership and lifetime
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/01-thread-management.md
// Check: d2x checker concurrency-01-thread-management-0
// Book: C++ Concurrency in Action, Second Edition, chapter 2.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

class JoiningThread {
    std::thread thread_;
public:
    explicit JoiningThread(std::thread thread) : thread_(std::move(thread)) {}
    ~JoiningThread() {
        if (thread_.joinable()) D2X_YOUR_ANSWER;
    }
    JoiningThread(const JoiningThread&) = delete;
    JoiningThread& operator=(const JoiningThread&) = delete;
};

void write_result(int& result) { result = 42; }

bool run_case() {
    int result = 0; // outlives the joining owner
    try {
        JoiningThread owner(std::thread(write_result, D2X_YOUR_ANSWER));
        throw std::runtime_error("leave scope");
    } catch (const std::runtime_error&) {}
    return result == 42;
}

int main() {
    d2x::check(run_case(), "Thread ownership and lifetime");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
