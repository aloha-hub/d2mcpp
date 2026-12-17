// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/16-memory-orders/1.cpp
// Exercise/练习: concurrency | 16-memory-orders | 两位生产者，谁能读到完整结果
// Tips/提示: 选取发布位图和读取结果所需的最弱内存序，要求两个完成位齐全。
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/memory_order
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/16-memory-orders.md
// Auto-Checker/自动检测命令: d2x checker concurrency-16-memory-orders-1

// 1. 选取发布位图和读取结果所需的最弱内存序，要求两个完成位齐全。
import std;
import d2x;

constexpr auto mark = D2X_YOUR_ANSWER;
constexpr auto inspect = D2X_YOUR_ANSWER;
constexpr unsigned both = D2X_YOUR_ANSWER;
static_assert(mark == std::memory_order_release, "publish without acquiring");
static_assert(inspect == std::memory_order_acquire, "receive both writes");
static_assert(both == 3u, "require both producers");

class PairSum {
    int values_[2] = {};
    std::atomic<unsigned> ready_{0};
public:
    int poll() const {
        if (ready_.load(inspect) != both) return 0;
        return values_[0] + values_[1];
    }

    template<unsigned I>
    int publish(int value) {
        static_assert(I < 2, "one slot per producer");
        values_[I] = value;
        ready_.fetch_or(1u << I, mark);
        return poll();
    }
};

bool run_case() {
    PairSum left, right;
    if (left.poll() != 0 || left.publish<0>(12) != 0 ||
        left.publish<1>(30) != 42 || right.publish<1>(6) != 0 ||
        right.publish<0>(4) != 10) return false;

    PairSum joint;
    auto producer = std::async(std::launch::async, [&] {
        return joint.publish<0>(15);
    });
    const int b = joint.publish<1>(27);
    const int a = producer.get();
    return (a == 0 || a == 42) && (b == 0 || b == 42) &&
           (a == 42 || b == 42) && joint.poll() == 42;
}

int main() {
    d2x::check(run_case(), "both publications must reach the last producer through the mask");
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
