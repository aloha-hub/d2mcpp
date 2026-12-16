// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/concurrency/tests/22-parallel-sort/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

using Position = std::vector<int>::iterator;

void parallel_sort(Position first, Position last, unsigned budget) {
    const auto n = last - first;
    if (budget < 2 || n <= 32) {
        std::sort(first, last);
        return;
    }
    const auto mid = first + n / 2;
    const unsigned left_budget = budget / 2;
    auto left = std::async(std::launch::async, [=] {
        parallel_sort(first, mid, left_budget);
    });
    parallel_sort(mid, last, budget - left_budget);
    left.get();
    std::inplace_merge(first, mid, last);
}

bool run_case() {
    for (int n : {0, 1, 32, 33, 257}) {
        std::vector<int> input;
        for (int i = n; i > 0; --i) input.push_back(i % 17 - 8);
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        for (unsigned budget : {0u, 1u, 3u, 4u}) {
            auto values = input;
            parallel_sort(values.begin(), values.end(), budget);
            if (values != expected) return false;
        }
    }
    return true;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
