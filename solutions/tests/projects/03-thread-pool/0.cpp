// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/03-thread-pool/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class Pool {
    using Job = std::packaged_task<void()>;
    std::mutex mutex;
    std::condition_variable ready;
    std::queue<Job> jobs;
    bool closed = false;
    std::vector<std::thread> threads;

    void work() {
        for (;;) {
            Job job;
            {
                std::unique_lock lock(mutex);
                ready.wait(lock, [&] { return closed || !jobs.empty(); });
                if (jobs.empty()) return;
                job = std::move(jobs.front());
                jobs.pop();
            }
            job();
        }
    }
    void join() {
        for (auto& t : threads) t.join();
    }
public:
    explicit Pool(unsigned n) {
        if (!n) throw std::invalid_argument("no workers");
        threads.reserve(n);
        try {
            for (unsigned i = 0; i < n; ++i)
                threads.emplace_back([this] { work(); });
        } catch (...) {
            close();
            join();
            throw;
        }
    }
    ~Pool() { close(); join(); }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        ready.notify_all();
    }

    template<class F, class... A>
    auto submit(F&& f, A&&... args) {
        using R = std::invoke_result_t<std::decay_t<F>, std::decay_t<A>...>;
        auto call = [fn = std::forward<F>(f),
                     values = std::tuple<std::decay_t<A>...>(std::forward<A>(args)...)]
                    () mutable -> R {
            return std::apply(std::move(fn), std::move(values));
        };
        std::packaged_task<R()> task(std::move(call));
        auto result = task.get_future();
        Job job([t = std::move(task)]() mutable { t(); });
        {
            std::lock_guard lock(mutex);
            if (closed) throw std::runtime_error("pool closed");
            jobs.push(std::move(job));
        }
        ready.notify_one();
        return result;
    }
};

bool run_case() {
    try { Pool invalid(0); return false; }
    catch (const std::invalid_argument&) {}

    int written = 0;
    std::future<std::unique_ptr<int>> drained;
    bool rejected = false, delivered = false;
    {
        Pool pool(1);
        std::promise<void> release;
        auto wait = pool.submit([gate = release.get_future()] { gate.wait(); });
        auto failed = pool.submit([]() -> int { throw std::domain_error("bad input"); });
        auto write = pool.submit([](int& out) { out = 9; }, std::ref(written));
        drained = pool.submit([x = std::make_unique<int>(4)](std::unique_ptr<int> y) {
            *y += *x;
            return y;
        }, std::make_unique<int>(3));
        pool.close();
        pool.close();
        release.set_value();
        try { (void)pool.submit([] {}); }
        catch (const std::runtime_error&) { rejected = true; }
        wait.get();
        try { (void)failed.get(); }
        catch (const std::domain_error&) { delivered = true; }
        write.get();
    }
    auto answer = drained.get();
    return rejected && delivered && written == 9 && answer && *answer == 7;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
