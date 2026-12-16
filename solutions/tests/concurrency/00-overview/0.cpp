// Reference solution: src/concurrency/tests/00-overview/0.cpp
// license: Apache-2.0

import std;
import d2x;

bool run_case() {
    int result = 0;
    std::thread worker([&result] { result = 42; });
    worker.join();
    const unsigned hint = std::thread::hardware_concurrency();
    const unsigned budget = std::max(1u, hint);
    return result == 42 && budget >= 1;
}

int main() {
    d2x::check(run_case(), "Roadmap and a first concurrent program");
    return 0;
}
