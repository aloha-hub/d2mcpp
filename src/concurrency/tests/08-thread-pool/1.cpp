// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/08-thread-pool/1.cpp
// Exercise/练习: concurrency | 08-thread-pool | 取消排队任务后，谁来兑现 future
// Tips/提示: 关停提交并在锁外丢弃待领任务，检查取消的错误码。
// Docs/文档: https://en.cppreference.com/w/cpp/thread/packaged_task
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/08-thread-pool.md
// Auto-Checker/自动检测命令: d2x checker concurrency-08-thread-pool-1

// 1. 关停提交并在锁外丢弃待领任务，检查取消的错误码。
import std;
import d2x;

using Job = std::packaged_task<int()>;

class Pending {
    std::mutex mutex_;
    std::list<Job> jobs_;
    bool closed_ = false;
public:
    bool submit(Job& job) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (D2X_YOUR_ANSWER) return false;
        jobs_.push_back(std::move(job));
        return true;
    }

    Job claim() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (jobs_.empty()) return Job{};
        Job job = std::move(jobs_.front());
        jobs_.pop_front();
        return job;
    }

    std::size_t cancel_pending() {
        std::list<Job> dropped;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            D2X_YOUR_ANSWER;
            D2X_YOUR_ANSWER;
        }
        return dropped.size();
    }
};

bool broken(std::future<int>& result) {
    if (result.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return false;
    try { (void)result.get(); }
    catch (const std::future_error& e) {
        return e.code() == D2X_YOUR_ANSWER;
    }
    return false;
}

bool run_case() {
    Pending q;
    Job first([] { return 42; }), second([] { return 7; }), third([] { return 8; });
    auto a = first.get_future(), b = second.get_future(), c = third.get_future();
    if (!q.submit(first) || !q.submit(second) || !q.submit(third) || q.submit(first))
        return false;
    Job owned = q.claim();
    if (!owned.valid() || q.cancel_pending() != 2 || q.cancel_pending() != 0 ||
        q.claim().valid() || !broken(b) || !broken(c)) return false;

    Job late([] { return 9; });
    if (q.submit(late) || !late.valid()) return false;
    auto worker = std::async(std::launch::async, std::move(owned));
    worker.get();
    return a.wait_for(std::chrono::seconds(0)) == std::future_status::ready &&
           a.get() == 42;
}

int main() {
    d2x::check(run_case(), "cancel only unclaimed jobs, signal broken promises and honor prior claims");
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
