// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/11-call-once/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

class Settings {
    std::once_flag once;
    int attempts = 0;
    int port = 0;
public:
    int read() {
        std::call_once(once, [this] {
            if (++attempts == 1) throw std::runtime_error("retry");
            port = 8080;
        });
        return port;
    }
    int tries_after_join() const { return attempts; }
};

bool run_case() {
    Settings s;
    try { s.read(); return false; }
    catch (const std::runtime_error&) {}
    auto a = std::async(std::launch::async, [&] { return s.read(); });
    int b = s.read();
    return a.get() == 8080 && b == 8080 && s.tries_after_join() == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
