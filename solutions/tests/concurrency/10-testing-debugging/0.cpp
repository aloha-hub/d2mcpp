// Reference solution: src/concurrency/tests/10-testing-debugging/0.cpp
// license: Apache-2.0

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

int main() {
    d2x::check(run_case(), "Testing logical races and debugging");
    return 0;
}
