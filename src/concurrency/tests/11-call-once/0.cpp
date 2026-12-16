// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/11-call-once/0.cpp
// Exercise/练习: concurrency | 11-call-once | 一次成功与失败重试 - call_once
// Tips/提示: 让同一标志串行执行初始化，验证两次尝试和两个成功读者。
// Docs/文档: https://en.cppreference.com/w/cpp/thread/call_once
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/11-call-once.md
// Auto-Checker/自动检测命令: d2x checker concurrency-11-call-once-0

// 1. 让同一标志串行执行初始化，验证两次尝试和两个成功读者。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
