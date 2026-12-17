// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/05-lock-based-queue/1.cpp
// Exercise/练习: concurrency | 05-lock-based-queue | Retry an entire batch without losing ownership
// Tips/提示: Distinguish invalid batches from temporary pressure and splice all accepted nodes at the tail.
// Docs/文档: https://en.cppreference.com/w/cpp/container/list/splice
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/05-lock-based-queue.md
// Auto-Checker/自动检测命令: d2x checker concurrency-05-lock-based-queue-1

// 1. Distinguish invalid batches from temporary pressure and splice all accepted nodes at the tail.
import std;
import d2x;

enum class Admission { accepted, invalid, full, closed };

class BatchQueue {
    std::mutex mutex_;
    std::list<int> items_;
    const std::size_t limit_ = 3;
    bool closed_ = false;
public:
    Admission offer(std::list<int>& batch) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) return Admission::closed;
        if (D2X_YOUR_ANSWER) return Admission::invalid;
        if (D2X_YOUR_ANSWER) return Admission::full;
        D2X_YOUR_ANSWER;
        return Admission::accepted;
    }

    std::optional<int> try_pop() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (items_.empty()) return std::nullopt;
        int value = items_.front();
        items_.pop_front();
        return value;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
};

bool run_case() {
    using A = Admission;
    BatchQueue q;
    std::list<int> empty, big{1, 2, 3, 4}, first{0}, a{1, 2}, b{3, 4};
    if (q.offer(empty) != A::invalid || q.offer(big) != A::invalid ||
        big != std::list<int>{1, 2, 3, 4} || q.offer(first) != A::accepted ||
        !first.empty()) return false;

    auto other = std::async(std::launch::async, [&] { return q.offer(a); });
    auto right = q.offer(b);
    auto left = other.get();
    const bool a_won = left == A::accepted;
    if ((a_won ? right : left) != A::full || (!a_won && right != A::accepted))
        return false;
    auto& retry = a_won ? b : a;
    int win = a_won ? 1 : 3, lose = a_won ? 3 : 1;
    if (!(a_won ? a : b).empty() || retry != std::list<int>{lose, lose + 1})
        return false;

    if (q.try_pop() != 0 || q.offer(retry) != A::full ||
        q.try_pop() != win || q.offer(retry) != A::accepted ||
        !retry.empty()) return false;
    q.close();
    return q.offer(big) == A::closed && q.try_pop() == win + 1 &&
           q.try_pop() == lose && q.try_pop() == lose + 1 && !q.try_pop();
}

int main() {
    d2x::check(run_case(), "admit one intact batch, preserve the loser and drain in FIFO order");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
