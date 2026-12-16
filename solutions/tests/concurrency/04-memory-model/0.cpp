// Reference solution: src/concurrency/tests/04-memory-model/0.cpp
// license: Apache-2.0

import std;
import d2x;

bool run_case() {
    int payload = 0;
    std::atomic<bool> ready{false};
    std::atomic<int> statistics{0};
    std::thread producer([&] {
        payload = 42;
        statistics.fetch_add(1, std::memory_order_relaxed);
        ready.store(true, std::memory_order_release);
    });
    while (!ready.load(std::memory_order_acquire)) std::this_thread::yield();
    const int observed = payload; // publication, before join
    producer.join();
    return observed == 42 && statistics.load(std::memory_order_relaxed) == 1;
}

int main() {
    d2x::check(run_case(), "The memory model and atomics");
    return 0;
}
