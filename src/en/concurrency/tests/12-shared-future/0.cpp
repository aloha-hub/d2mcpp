// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/12-shared-future/0.cpp
// Exercise/练习: concurrency | 12-shared-future | One publication and multiple readers with shared_future
// Tips/提示: Convert the unique handle and fulfill the promise, checking repeated retrieval.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/shared_future
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/12-shared-future.md
// Auto-Checker/自动检测命令: d2x checker concurrency-12-shared-future-0

// 1. Convert the unique handle and fulfill the promise, checking repeated retrieval.
import std;
import d2x;

bool run_case() {
    std::promise<int> source;
    auto once = source.get_future();
    auto shared = once.D2X_YOUR_ANSWER();
    auto read = [shared] { return shared.get() + 1; };
    auto worker = std::async(std::launch::async, read);
    source.D2X_YOUR_ANSWER(20);
    int first = shared.get();
    int second = shared.get();
    return !once.valid() && shared.valid() && first == 20
        && second == 20 && worker.get() == 21;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
