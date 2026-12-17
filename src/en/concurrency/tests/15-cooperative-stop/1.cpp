// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/15-cooperative-stop/1.cpp
// Exercise/练习: concurrency | 15-cooperative-stop | Stop between computing a chunk and committing it
// Tips/提示: Recognize the first stop request and distinguish skipped, discarded and committed chunks.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/lock_guard
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/15-cooperative-stop.md
// Auto-Checker/自动检测命令: d2x checker concurrency-15-cooperative-stop-1

// 1. Recognize the first stop request and distinguish skipped, discarded and committed chunks.
import std;
import d2x;

enum class Step { skipped, discarded, committed };

class ChunkLog {
    std::mutex mutex_;
    bool stopped_ = false;
    std::vector<int> results_;
public:
    bool request() {
        std::lock_guard<std::mutex> lock(mutex_);
        const bool first = D2X_YOUR_ANSWER;
        stopped_ = true;
        return first;
    }

    template<class Compute>
    Step process(Compute compute) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopped_) return D2X_YOUR_ANSWER;
        }
        const int local = compute();
        std::lock_guard<std::mutex> lock(mutex_);
        if (D2X_YOUR_ANSWER) return D2X_YOUR_ANSWER;
        results_.push_back(local);
        return Step::committed;
    }

    std::vector<int> snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        return results_;
    }
};

bool run_case() {
    ChunkLog log;
    if (log.process([] { return 3; }) != Step::committed) return false;
    bool first = false;
    auto middle = log.process([&] {
        auto stop = std::async(std::launch::async, [&] { return log.request(); });
        first = stop.get();
        return 5;
    });
    int calls = 0;
    auto late = log.process([&] { ++calls; return 7; });
    if (!first || log.request() || middle != Step::discarded ||
        late != Step::skipped || calls != 0 || log.snapshot() != std::vector<int>{3})
        return false;

    ChunkLog race;
    auto worker = std::async(std::launch::async, [&] {
        return race.process([] { return 11; });
    });
    race.request();
    auto at_stop = race.snapshot();
    Step outcome = worker.get();
    return race.snapshot() == at_stop &&
           (outcome == Step::committed ? at_stop == std::vector<int>{11}
                                       : at_stop.empty());
}

int main() {
    d2x::check(run_case(), "stop freezes the committed prefix and skips future callbacks");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
