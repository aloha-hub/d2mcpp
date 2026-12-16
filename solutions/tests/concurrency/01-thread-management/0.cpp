// Reference solution: src/concurrency/tests/01-thread-management/0.cpp
// license: Apache-2.0

import std;
import d2x;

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

int main() {
    d2x::check(run_case(), "Thread ownership and lifetime");
    return 0;
}
