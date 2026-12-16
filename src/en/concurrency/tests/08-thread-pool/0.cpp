// d2mcpp | concurrency | 08-thread-pool | A thread pool with futures and draining shutdown
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/08-thread-pool.md
// Check: d2x checker concurrency-08-thread-pool-0
// Book: C++ Concurrency in Action, Second Edition, chapter 9.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

class ThreadPool {
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<std::function<void()>> tasks_;
    bool closed_ = false;
    std::vector<std::thread> workers_;

    void work() {
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                changed_.wait(lock, [this] { return D2X_YOUR_ANSWER; });
                if (D2X_YOUR_ANSWER) return; // closed and drained
                task = std::move(tasks_.front());
                tasks_.pop_front();
            }
            task(); // execute outside the queue lock
        }
    }
    void join() {
        for (auto& worker : workers_) if (worker.joinable()) worker.join();
    }
public:
    explicit ThreadPool(unsigned count) {
        if (count == 0) throw std::invalid_argument("zero workers");
        workers_.reserve(count);
        try {
            for (unsigned i = 0; i < count; ++i)
                workers_.emplace_back([this] { work(); });
        } catch (...) {
            close();
            join(); // constructor failure still joins already created threads
            throw;
        }
    }
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ~ThreadPool() { D2X_YOUR_ANSWER; join(); }
    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        changed_.notify_all();
    }
    std::future<int> submit(std::function<int()> function) {
        auto task = std::make_shared<std::packaged_task<int()>>(std::move(function));
        auto result = task->get_future();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_) throw std::runtime_error("pool closed");
            tasks_.emplace_back([task] { (*task)(); });
        }
        changed_.notify_one();
        return result;
    }
};

bool run_case() {
    bool zero_rejected = false, submission_rejected = false, exception_delivered = false;
    try { ThreadPool invalid(0); }
    catch (const std::invalid_argument&) { zero_rejected = true; }
    std::future<int> drained;
    {
        ThreadPool pool(2);
        auto value = pool.submit([] { return 42; });
        auto error = pool.submit([]() -> int { throw std::runtime_error("task failure"); });
        drained = pool.submit([] { return 7; });
        pool.close();
        try { (void)pool.submit([] { return 0; }); }
        catch (const std::runtime_error&) { submission_rejected = true; }
        if (value.get() != 42) return false;
        try { (void)error.get(); }
        catch (const std::runtime_error&) { exception_delivered = true; }
    }
    return zero_rejected && submission_rejected && exception_delivered && drained.get() == 7;
}

int main() {
    d2x::check(run_case(), "A thread pool with futures and draining shutdown");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
