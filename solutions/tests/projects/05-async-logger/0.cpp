// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/05-async-logger/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

using Batch = std::vector<std::string>;
enum class Status { accepted, full, closed };

class Logger {
    const std::size_t limit;
    std::function<void(const Batch&)> sink;
    std::mutex mutex;
    std::condition_variable data, space;
    Batch pending;
    bool closed = false;
    std::exception_ptr failure;
    std::thread worker;

    void run() {
        Batch batch;
        for (;;) {
            {
                std::unique_lock lock(mutex);
                data.wait(lock, [&] { return closed || !pending.empty(); });
                if (pending.empty()) return;
                batch.swap(pending);
            }
            space.notify_all();
            try {
                sink(batch);
            } catch (...) {
                failure = std::current_exception();
                close();
                return;
            }
            batch.clear();
        }
    }
public:
    Logger(std::size_t n, std::function<void(const Batch&)> output)
        : limit(n), sink(std::move(output)) {
        if (!n) throw std::invalid_argument("zero capacity");
        worker = std::thread([this] { run(); });
    }
    Status log(std::string line, bool wait = true) {
        {
            std::unique_lock lock(mutex);
            if (wait)
                space.wait(lock, [&] { return closed || pending.size() < limit; });
            if (closed) return Status::closed;
            if (pending.size() == limit) return Status::full;
            pending.push_back(std::move(line));
        }
        data.notify_one();
        return Status::accepted;
    }
    void close() {
        {
            std::lock_guard lock(mutex);
            closed = true;
        }
        data.notify_all();
        space.notify_all();
    }
    void finish() {
        close();
        if (worker.joinable()) worker.join();
        if (failure) std::rethrow_exception(failure);
    }
    ~Logger() {
        close();
        if (worker.joinable()) worker.join();
    }
};

bool run_case() {
    std::vector<Batch> batches;
    std::promise<void> entered, release;
    auto gate = release.get_future();
    Logger logger(2, [&](const Batch& batch) {
        if (batches.empty()) {
            entered.set_value();
            gate.wait();
        }
        batches.push_back(batch);
    });
    struct ReleaseGate {
        std::promise<void>& signal;
        ~ReleaseGate() { signal.set_value(); }
    };
    {
        ReleaseGate guard{release};
        if (logger.log("A") != Status::accepted) return false;
        entered.get_future().wait();
        if (logger.log("B") != Status::accepted || logger.log("C") != Status::accepted
            || logger.log("D", false) != Status::full) return false;
        auto waiting = std::async(std::launch::async, [&] { return logger.log("E"); });
        logger.close();
        if (waiting.get() != Status::closed || logger.log("F") != Status::closed)
            return false;
    }
    logger.finish();
    if (batches != std::vector<Batch>{{"A"}, {"B", "C"}})
        return false;

    Logger broken(1, [](const Batch&) { throw std::runtime_error("write failed"); });
    broken.log("X");
    try { broken.finish(); }
    catch (const std::runtime_error&) { return broken.log("Y") == Status::closed; }
    return false;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
