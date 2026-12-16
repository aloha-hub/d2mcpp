// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/18-lock-free-queue/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class BatchQueue {
    struct Node {
        explicit Node(int v) : value(v) {}
        const int value;
        std::atomic<Node*> next{nullptr};
    };
    Node root_{0};
    std::atomic<Node*> head_{&root_}, tail_{&root_};
public:
    ~BatchQueue() {
        Node* p = root_.next.load();
        while (p) {
            Node* next = p->next.load();
            delete p;
            p = next;
        }
    }

    void push(int value) {
        Node* fresh = new Node(value);
        for (;;) {
            Node* t = tail_.load();
            Node* next = t->next.load();
            if (t != tail_.load()) continue;
            if (next) {
                tail_.compare_exchange_strong(t, next);
            } else if (t->next.compare_exchange_strong(next, fresh)) {
                tail_.compare_exchange_strong(t, fresh);
                return;
            }
        }
    }

    bool try_pop(int& value) {
        for (;;) {
            Node* h = head_.load();
            Node* t = tail_.load();
            Node* next = h->next.load();
            if (h != head_.load()) continue;
            if (h == t) {
                if (!next) return false;
                tail_.compare_exchange_strong(t, next);
            } else if (head_.compare_exchange_strong(h, next)) {
                value = next->value;
                return true;
            }
        }
    }
};

bool run_case() {
    BatchQueue q;
    int value = 0;
    if (q.try_pop(value)) return false;
    q.push(5);
    q.push(7);
    if (!q.try_pop(value) || value != 5 || !q.try_pop(value)
        || value != 7 || q.try_pop(value)) return false;

    auto produce = [&](int base) {
        for (int i = 0; i < 64; ++i) q.push(base + i);
    };
    auto drain = [&] {
        std::vector<int> out;
        int item;
        while (q.try_pop(item)) out.push_back(item);
        return out;
    };
    auto a = std::async(std::launch::async, produce, 0);
    auto b = std::async(std::launch::async, produce, 64);
    auto first = std::async(std::launch::async, drain);
    auto items = drain();
    a.get();
    b.get();
    auto rest = first.get();
    items.insert(items.end(), rest.begin(), rest.end());
    while (q.try_pop(value)) items.push_back(value);
    std::sort(items.begin(), items.end());
    if (items.size() != 128) return false;
    for (int i = 0; i < 128; ++i) if (items[i] != i) return false;
    return true;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
