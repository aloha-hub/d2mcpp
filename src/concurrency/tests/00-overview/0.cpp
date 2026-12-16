// d2mcpp | concurrency | 00-overview | 学习路线与第一个并发程序
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/00-overview.md
// Check: d2x checker concurrency-00-overview-0
// Book: C++ Concurrency in Action, Second Edition, chapter 1.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

bool run_case() {
    int result = 0;
    std::thread worker([&result] { result = 42; });
    D2X_YOUR_ANSWER;
    const unsigned hint = std::thread::hardware_concurrency();
    const unsigned budget = std::max(1u, hint);
    return result == 42 && budget >= 1;
}

int main() {
    d2x::check(run_case(), "学习路线与第一个并发程序");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
