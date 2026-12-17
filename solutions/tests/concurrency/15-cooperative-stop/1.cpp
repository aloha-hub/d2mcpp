// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/15-cooperative-stop/1.cpp
// CI and maintainers only. Start with the exercise above.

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
        const bool first = !stopped_;
        stopped_ = true;
        return first;
    }

    template<class Compute>
    Step process(Compute compute) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopped_) return Step::skipped;
        }
        const int local = compute();
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_) return Step::discarded;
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
    return 0;
}
