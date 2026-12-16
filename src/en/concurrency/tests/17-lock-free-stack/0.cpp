// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/17-lock-free-stack/0.cpp
// Exercise/练习: concurrency | 17-lock-free-stack | A Treiber stack with batch reclamation
// Tips/提示: Refresh the new node’s successor on failed push and advance the top to its old successor on successful pop.
// Docs/文档: https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/17-lock-free-stack.md
// Auto-Checker/自动检测命令: d2x checker concurrency-17-lock-free-stack-0

// 1. Refresh the new node’s successor on failed push and advance the top to its old successor on successful pop.
import std;
import d2x;

template<std::size_t Capacity>
class BatchStack {
    struct Node { int value; Node* next; };
    std::array<Node, Capacity> nodes_{};
    std::atomic<std::size_t> used_{0};
    std::atomic<Node*> top_{nullptr};
public:
    bool try_push(int value) {
        auto i = used_.load();
        do {
            if (i == Capacity) return false;
        } while (!used_.compare_exchange_strong(i, i + 1));
        Node* fresh = &nodes_[i];
        fresh->value = value;
        fresh->next = top_.load();
        while (!top_.compare_exchange_strong(D2X_YOUR_ANSWER, fresh)) {}
        return true;
    }

    bool try_pop(int& value) {
        Node* seen = top_.load();
        while (seen) {
            if (top_.compare_exchange_strong(seen, D2X_YOUR_ANSWER)) {
                value = seen->value;
                return true;
            }
        }
        return false;
    }

    bool uses_lock_free_atomics() const {
        return used_.is_lock_free() && top_.is_lock_free();
    }
};

bool run_case() {
    BatchStack<2> small;
    int item = -1;
    if (small.try_pop(item) || !small.try_push(5) || !small.try_push(7)
        || !small.try_pop(item) || item != 7 || !small.try_pop(item)
        || item != 5 || small.try_push(9)) return false;

    BatchStack<128> stack;
    auto fill = [&](int start) {
        for (int i = 0; i < 64; ++i)
            if (!stack.try_push(start + i)) return false;
        return true;
    };
    auto producer = std::async(std::launch::async, fill, 64);
    if (!fill(0) || !producer.get()) return false;
    auto drain = [&] {
        std::vector<int> items;
        int v;
        while (stack.try_pop(v)) items.push_back(v);
        return items;
    };
    auto consumer = std::async(std::launch::async, drain);
    auto items = drain();
    auto rest = consumer.get();
    items.insert(items.end(), rest.begin(), rest.end());
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return !stack.try_pop(item);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
