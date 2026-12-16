// d2mcpp | concurrency | 04-memory-model | The memory model and atomics
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/04-memory-model.md
// Check: d2x checker concurrency-04-memory-model-0
// Book: C++ Concurrency in Action, Second Edition, chapter 5.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

bool run_case() {
    int payload = 0;
    std::atomic<bool> ready{false};
    std::atomic<int> statistics{0};
    std::thread producer([&] {
        payload = 42;
        statistics.fetch_add(1, std::memory_order_relaxed);
        ready.store(true, D2X_YOUR_ANSWER);
    });
    while (!ready.load(D2X_YOUR_ANSWER)) std::this_thread::yield();
    const int observed = payload; // publication, before join
    producer.join();
    return observed == 42 && statistics.load(std::memory_order_relaxed) == 1;
}

int main() {
    d2x::check(run_case(), "The memory model and atomics");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
