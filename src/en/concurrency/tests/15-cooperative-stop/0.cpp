// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/15-cooperative-stop/0.cpp
// Exercise/练习: concurrency | 15-cooperative-stop | Cooperative stop and blocked waits
// Tips/提示: Persist the request under lock, wake everyone and handle late arrivals.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/condition_variable/wait
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/15-cooperative-stop.md
// Auto-Checker/自动检测命令: d2x checker concurrency-15-cooperative-stop-0

// 1. Persist the request under lock, wake everyone and handle late arrivals.
import std;
import d2x;

template<class Signal>
void wake_waiters(Signal& signal) {
    signal.D2X_YOUR_ANSWER();
}

struct WakeProbe {
    bool all = false;
    void notify_all() { all = true; }
    void notify_one() { all = false; }
};

class StopGate {
    std::mutex m;
    std::condition_variable cv;
    bool stopped = false;
public:
    void request() {
        {
            std::lock_guard<std::mutex> lock(m);
            D2X_YOUR_ANSWER;
        }
        wake_waiters(cv);
    }
    bool wait() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return D2X_YOUR_ANSWER; });
        return stopped;
    }
};

bool run_case() {
    WakeProbe probe;
    wake_waiters(probe);
    if (!probe.all) return false;
    StopGate gate;
    auto worker = std::async(std::launch::async, [&] { return gate.wait(); });
    gate.request();
    gate.request();
    return worker.get() && gate.wait();
}

int main() {
    d2x::check(run_case(), "broadcast to all waiters and persist the stop request");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
