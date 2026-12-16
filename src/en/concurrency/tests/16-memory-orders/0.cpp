// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/16-memory-orders/0.cpp
// Exercise/练习: concurrency | 16-memory-orders | Six memory orders and a two-way handoff
// Tips/提示: Choose the weakest sufficient orders for the counter, the two-way exchange, publication and reading the acknowledgement.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/memory_order
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/16-memory-orders.md
// Auto-Checker/自动检测命令: d2x checker concurrency-16-memory-orders-0

// 1. Choose the weakest sufficient orders for the counter, the two-way exchange, publication and reading the acknowledgement.
import std;
import d2x;

bool run_case() {
    constexpr auto count_order = D2X_YOUR_ANSWER;
    constexpr auto exchange_order = D2X_YOUR_ANSWER;
    constexpr auto publish_order = D2X_YOUR_ANSWER;
    constexpr auto receive_order = D2X_YOUR_ANSWER;
    static_assert(count_order == std::memory_order_relaxed, "count only");
    static_assert(exchange_order == std::memory_order_acq_rel, "read and publish");
    static_assert(publish_order == std::memory_order_release, "publish payload");
    static_assert(receive_order == std::memory_order_acquire, "read receipt");

    int payload = 0, factor = 0, receipt = 0;
    std::atomic<int*> slot{nullptr};
    std::atomic<int> copies{0};
    auto reader = std::async(std::launch::async, [&] {
        int* p;
        while (!(p = slot.load(std::memory_order_consume)))
            std::this_thread::yield();
        receipt = *p;
        copies.fetch_add(1, count_order);
        int* old = slot.exchange(nullptr, exchange_order);
        return old == p && receipt * factor == 42;
    });
    payload = 7;
    factor = 6;
    slot.store(&payload, publish_order);
    while (slot.load(receive_order) != nullptr)
        std::this_thread::yield();
    const int echoed = receipt;
    return reader.get() && echoed == 7
        && copies.load(std::memory_order_seq_cst) == 1;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
