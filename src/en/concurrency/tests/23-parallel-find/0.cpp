// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/concurrency/tests/23-parallel-find/0.cpp
// Exercise/练习: concurrency | 23-parallel-find | Parallel find and the earliest match
// Tips/提示: Complete the pruning condition and atomic minimum so duplicates select the smallest index.
// Docs/文档: https://en.cppreference.com/w/cpp/algorithm/find
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/23-parallel-find.md
// Auto-Checker/自动检测命令: d2x checker concurrency-23-parallel-find-0

// 1. Complete the pruning condition and atomic minimum so duplicates select the smallest index.
import std;
import d2x;

void search_block(const std::vector<int>& values, int target,
                  std::size_t begin, std::size_t end,
                  std::atomic<std::size_t>& best) {
    for (auto i = begin; i < end; ++i) {
        auto limit = best.load(std::memory_order_relaxed);
        if (D2X_YOUR_ANSWER) break;
        if (values[i] != target) continue;
        while (D2X_YOUR_ANSWER && !best.compare_exchange_weak(
                limit, D2X_YOUR_ANSWER, std::memory_order_relaxed)) {}
        break;
    }
}

std::size_t parallel_find(const std::vector<int>& values, int target,
                          std::size_t workers) {
    const auto n = values.size();
    if (!n) return 0;
    workers = std::min(n, std::max<std::size_t>(1, workers));
    const auto width = n / workers;
    std::atomic<std::size_t> best{n};
    std::vector<std::future<void>> tasks;
    for (std::size_t k = 1; k < workers; ++k) {
        const auto first = k * width;
        const auto last = k + 1 == workers ? n : first + width;
        tasks.push_back(std::async(std::launch::async, [&, first, last] {
            search_block(values, target, first, last, best);
        }));
    }
    search_block(values, target, 0, width, best);
    for (auto& task : tasks) task.get();
    return best.load(std::memory_order_relaxed);
}

bool run_case() {
    const std::vector<int> values{5, 7, 3, 2, 7, 4, 7, 9};
    std::atomic<std::size_t> best{values.size()};
    search_block(values, 7, 4, 8, best);
    if (best.load() != 4) return false;
    search_block(values, 7, 0, 4, best);
    if (best.load() != 1 || parallel_find({}, 7, 3) != 0) return false;
    for (int key : {5, 7, 9, -1}) {
        const auto pos = std::find(values.begin(), values.end(), key);
        const auto index = static_cast<std::size_t>(pos - values.begin());
        for (auto workers : {0u, 1u, 3u, 10u})
            if (parallel_find(values, key, workers) != index) return false;
    }
    return true;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
