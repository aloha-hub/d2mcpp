// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/concurrency/tests/22-parallel-sort/0.cpp
// Exercise/练习: concurrency | 22-parallel-sort | 限制并行度的归并排序 - parallel sort
// Tips/提示: 计算中点，分配剩余预算，在异步任务完成后归并相邻的有序区间。
// Docs/文档: https://en.cppreference.com/w/cpp/algorithm/inplace_merge
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/22-parallel-sort.md
// Auto-Checker/自动检测命令: d2x checker concurrency-22-parallel-sort-0

// 1. 计算中点，分配剩余预算，在异步任务完成后归并相邻的有序区间。
import std;
import d2x;

using Position = std::vector<int>::iterator;

void parallel_sort(Position first, Position last, unsigned budget) {
    const auto n = last - first;
    if (budget < 2 || n <= 32) {
        std::sort(first, last);
        return;
    }
    const auto mid = D2X_YOUR_ANSWER;
    const unsigned left_budget = budget / 2;
    auto left = std::async(std::launch::async, [=] {
        parallel_sort(first, mid, left_budget);
    });
    parallel_sort(mid, last, D2X_YOUR_ANSWER);
    left.get();
    D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
