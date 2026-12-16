// d2mcpp | concurrency | 06-lock-free-spsc | Nonblocking foundations: an SPSC ring
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/06-lock-free-spsc.md
// Check: d2x checker concurrency-06-lock-free-spsc-0
// Book: C++ Concurrency in Action, Second Edition, chapter 7.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

template<std::size_t Slots>
class SpscRing {
    static_assert(Slots >= 2, "one slot is reserved");
    std::array<int, Slots> data_{};
    std::atomic<std::size_t> read_{0}, write_{0};
public:
    bool try_push(int value) { // exactly one producer
        const auto write = write_.load(std::memory_order_relaxed);
        const auto next = (write + 1) % Slots;
        if (next == read_.load(std::memory_order_acquire)) return false;
        data_[write] = value;
        write_.store(next, D2X_YOUR_ANSWER);
        return true;
    }
    bool try_pop(int& value) { // exactly one consumer
        const auto read = read_.load(std::memory_order_relaxed);
        if (read == write_.load(std::memory_order_acquire)) return false;
        value = data_[read];
        read_.store((read + 1) % Slots, D2X_YOUR_ANSWER);
        return true;
    }
    bool indices_are_lock_free() const {
        return read_.is_lock_free() && write_.is_lock_free();
    }
};

bool run_case() {
    SpscRing<3> boundary; // usable capacity is two
    int value = 0;
    if (boundary.try_pop(value) || !boundary.try_push(7) ||
        !boundary.try_push(9) || boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 7 || !boundary.try_push(11)) return false;
    if (!boundary.try_pop(value) || value != 9 ||
        !boundary.try_pop(value) || value != 11 || boundary.try_pop(value)) return false;
    SpscRing<8> queue;
    bool ordered = true;
    std::thread consumer([&] {
        for (int i = 0; i < 5000; ++i) {
            int item = 0;
            while (!queue.try_pop(item)) std::this_thread::yield();
            if (item != i) ordered = false;
        }
    });
    for (int i = 0; i < 5000; ++i)
        while (!queue.try_push(i)) std::this_thread::yield();
    consumer.join();
    return ordered;
}

int main() {
    d2x::check(run_case(), "Nonblocking foundations: an SPSC ring");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
