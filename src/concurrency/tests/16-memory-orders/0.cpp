// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/16-memory-orders/0.cpp
// Exercise/练习: concurrency | 16-memory-orders | 六种内存序与双向发布 - memory orders
// Tips/提示: 为计数、双向交换、发布和回执读取分别选择满足协议的最弱内存序。
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/memory_order
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/16-memory-orders.md
// Auto-Checker/自动检测命令: d2x checker concurrency-16-memory-orders-0

// 1. 为计数、双向交换、发布和回执读取分别选择满足协议的最弱内存序。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
