// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/15-cooperative-stop/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class StopGate {
    std::mutex m;
    std::condition_variable cv;
    bool stopped = false;
public:
    void request() {
        {
            std::lock_guard<std::mutex> lock(m);
            stopped = true;
        }
        cv.notify_all();
    }
    bool wait() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait(lock, [&] { return stopped; });
        return stopped;
    }
};

bool run_case() {
    StopGate gate;
    auto worker = std::async(std::launch::async, [&] { return gate.wait(); });
    gate.request();
    gate.request();
    return worker.get() && gate.wait();
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
