// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/11-call-once/0.cpp
// Exercise/练习: concurrency | 11-call-once | One successful initialization with call_once
// Tips/提示: Serialize initialization and verify two attempts and two successful reads.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/call_once
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/11-call-once.md
// Auto-Checker/自动检测命令: d2x checker concurrency-11-call-once-0

// 1. Serialize initialization and verify two attempts and two successful reads.
import std;
import d2x;

class Settings {
    std::once_flag once;
    int attempts = 0;
    int port = 0;
public:
    int read() {
        std::D2X_YOUR_ANSWER(once, [this] {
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
