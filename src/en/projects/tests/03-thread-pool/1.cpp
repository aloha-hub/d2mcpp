// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/03-thread-pool/1.cpp
// Exercise/练习: projects | 03-thread-pool | Who wakes the future when work is cancelled?
// Tips/提示: Move claimed jobs, detach the cancelled queue under lock and identify abandoned results through futures.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/packaged_task/~packaged_task
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/03-thread-pool.md
// Auto-Checker/自动检测命令: d2x checker projects-03-thread-pool-1

// 1. Move claimed jobs, detach the cancelled queue under lock and identify abandoned results through futures.
import std;
import d2x;

class Pending {
    using Job = std::packaged_task<int()>;
    std::mutex mutex;
    std::list<Job> jobs;
    bool closed = false;
public:
    std::future<int> submit(Job job) {
        auto result = job.get_future();
        std::lock_guard lock(mutex);
        if (closed) throw std::logic_error("closed");
        jobs.push_back(std::move(job));
        return result;
    }

    Job claim() {
        std::lock_guard lock(mutex);
        if (jobs.empty()) return {};
        auto job = D2X_YOUR_ANSWER;
        jobs.pop_front();
        return job;
    }

    void cancel_pending() {
        std::list<Job> discarded;
        {
            std::lock_guard lock(mutex);
            D2X_YOUR_ANSWER;
            D2X_YOUR_ANSWER;
        }
        // Abandon pending shared states outside the critical section.
    }
};

bool run_case() {
    using Job = std::packaged_task<int()>;
    Pending queue;
    auto failed = queue.submit(Job([]() -> int { throw std::domain_error("task"); }));
    auto result = queue.submit(Job([] { return 42; }));
    bool ran = false;
    auto lost = queue.submit(Job([&] { ran = true; return 0; }));
    auto first = queue.claim();
    auto second = queue.claim();
    if (!first.valid() || !second.valid()) return false;

    queue.cancel_pending();
    queue.cancel_pending();
    if (queue.claim().valid() || lost.wait_for(std::chrono::seconds{0}) != std::future_status::ready)
        return false;
    try { (void)lost.get(); return false; }
    catch (const std::future_error& e) {
        if (e.code() != D2X_YOUR_ANSWER) return false;
    }
    try { (void)queue.submit(Job([] { return 1; })); return false; }
    catch (const std::logic_error&) {}

    if (result.wait_for(std::chrono::seconds{0}) != std::future_status::timeout) return false;
    auto worker = std::async(std::launch::async,
        [a = std::move(first), b = std::move(second)]() mutable { a(); b(); });
    worker.get();
    try { (void)failed.get(); }
    catch (const std::domain_error&) { return result.get() == 42 && !ran; }
    return false;
}

int main() {
    d2x::check(run_case(), "claimed, cancelled and rejected tasks must have distinct outcomes");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
