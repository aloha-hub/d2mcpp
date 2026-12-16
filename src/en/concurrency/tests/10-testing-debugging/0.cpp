// d2mcpp | concurrency | 10-testing-debugging | Testing logical races and debugging
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/10-testing-debugging.md
// Check: d2x checker concurrency-10-testing-debugging-0
// Book: C++ Concurrency in Action, Second Edition, chapter 11.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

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
        D2X_YOUR_ANSWER;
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

int main() {
    d2x::check(run_case(), "Testing logical races and debugging");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
