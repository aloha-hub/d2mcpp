// d2mcpp | concurrency | 05-lock-based-queue | A bounded queue with backpressure and close
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/05-lock-based-queue.md
// Check: d2x checker concurrency-05-lock-based-queue-0
// Book: C++ Concurrency in Action, Second Edition, chapter 6.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

class BoundedQueue {
    std::mutex mutex_;
    std::condition_variable readable_, writable_;
    std::deque<int> items_;
    const std::size_t capacity_;
    bool closed_ = false;
public:
    explicit BoundedQueue(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("zero capacity");
    }
    bool push(int value) {
        std::unique_lock<std::mutex> lock(mutex_);
        writable_.wait(lock, [this] { return D2X_YOUR_ANSWER; });
        if (closed_) return false;
        try {
            items_.push_back(value);
        } catch (...) {
            lock.unlock();
            writable_.notify_one(); // let another producer use the available slot
            throw;
        }
        lock.unlock();
        readable_.notify_one();
        return true;
    }
    std::optional<int> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        readable_.wait(lock, [this] { return D2X_YOUR_ANSWER; });
        if (items_.empty()) return std::nullopt;
        const int value = items_.front();
        items_.pop_front();
        lock.unlock();
        writable_.notify_one();
        return value;
    }
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        readable_.notify_all();
        D2X_YOUR_ANSWER;
    }
};

bool run_case() {
    bool rejected_zero = false;
    try { BoundedQueue invalid(0); }
    catch (const std::invalid_argument&) { rejected_zero = true; }
    BoundedQueue queue(1);
    int sum = 0, count = 0;
    std::thread consumer([&] {
        while (auto value = queue.pop()) { sum += *value; ++count; }
    });
    try {
        for (int i = 1; i <= 100; ++i) queue.push(i);
    } catch (...) {
        queue.close();
        consumer.join();
        throw;
    }
    queue.close();
    queue.close(); // idempotent
    consumer.join();
    BoundedQueue drain(2);
    drain.push(7);
    drain.push(9);
    drain.close();
    return rejected_zero && sum == 5050 && count == 100 && !queue.push(101) &&
           !queue.pop() && drain.pop() == 7 && drain.pop() == 9 && !drain.pop();
}

int main() {
    d2x::check(run_case(), "A bounded queue with backpressure and close");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
