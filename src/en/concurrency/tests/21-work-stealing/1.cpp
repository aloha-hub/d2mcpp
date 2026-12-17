// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/21-work-stealing/1.cpp
// Exercise/练习: concurrency | 21-work-stealing | Both queues are empty. Can the workers exit?
// Tips/提示: Separate temporary idleness from completion, validate the owner and count children at commit.
// Docs/文档: https://en.cppreference.com/w/cpp/container/list/splice
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/21-work-stealing.md
// Auto-Checker/自动检测命令: d2x checker concurrency-21-work-stealing-1

// 1. Separate temporary idleness from completion, validate the owner and count children at commit.
import std;
import d2x;

class TaskTree {
    std::mutex mutex_;
    std::list<int> queues_[2];
    int running_[2] = {};
    std::size_t pending_ = 1;
public:
    enum { busy = -2, done = -1, idle = 0 };
    TaskTree() { queues_[0].push_back(1); }

    int claim(bool worker) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (running_[worker]) return busy;
        auto& local = queues_[worker];
        auto& peer = queues_[!worker];
        if (local.empty() && peer.empty())
            return D2X_YOUR_ANSWER;
        if (!local.empty()) {
            running_[worker] = local.back();
            local.pop_back();
        } else {
            running_[worker] = peer.front();
            peer.pop_front();
        }
        return running_[worker];
    }

    bool finish(bool worker, int id, std::list<int> children) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (D2X_YOUR_ANSWER) return false;
        for (int child : children) if (child <= 0) return false;
        pending_ = D2X_YOUR_ANSWER;
        auto& q = queues_[worker];
        q.splice(q.end(), children);
        D2X_YOUR_ANSWER;
        return true;
    }
};

bool run_case() {
    TaskTree tree;
    const bool a = false, b = true;
    if (tree.claim(a) != 1 || tree.claim(a) != TaskTree::busy ||
        tree.claim(b) != TaskTree::idle || tree.finish(b, 1, {}) ||
        tree.finish(a, 1, {2, 0}) || !tree.finish(a, 1, {2, 3}) ||
        tree.finish(a, 1, {})) return false;

    auto thief = std::async(std::launch::async, [&] { return tree.claim(b); });
    int local = tree.claim(a);
    if (thief.get() != 2 || local != 3 || tree.finish(b, 3, {}) ||
        !tree.finish(a, 3, {}) || tree.claim(a) != TaskTree::idle)
        return false;
    if (!tree.finish(b, 2, {4}) || tree.claim(a) != 4 ||
        tree.claim(b) != TaskTree::idle || !tree.finish(a, 4, {}))
        return false;
    return tree.claim(a) == TaskTree::done && tree.claim(b) == TaskTree::done;
}

int main() {
    d2x::check(run_case(), "track queued and running jobs until the last descendant finishes");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
