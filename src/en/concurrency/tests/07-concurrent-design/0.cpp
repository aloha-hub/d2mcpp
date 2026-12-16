// d2mcpp | concurrency | 07-concurrent-design | Partitioning, local reduction, and performance
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/07-concurrent-design.md
// Check: d2x checker concurrency-07-concurrent-design-0
// Book: C++ Concurrency in Action, Second Edition, chapter 8.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

long long parallel_sum(const std::vector<int>& values, unsigned requested) {
    if (values.empty()) return 0;
    const std::size_t workers = std::min<std::size_t>(
        values.size(), std::min(8u, std::max(1u, requested)));
    std::vector<std::future<long long>> partials;
    partials.reserve(workers);
    for (std::size_t i = 0; i < workers; ++i) {
        const auto block = values.size() / workers;
        const auto extra = values.size() % workers;
        const auto begin = i * block + std::min(i, extra);
        const auto end = D2X_YOUR_ANSWER;
        partials.push_back(std::async(std::launch::async, [&, begin, end] {
            return std::accumulate(values.begin() + begin, values.begin() + end, 0LL);
        }));
    }
    long long total = 0;
    for (auto& partial : partials) total += D2X_YOUR_ANSWER;
    return total;
}

bool run_case() {
    std::vector<int> values(1003);
    std::iota(values.begin(), values.end(), -501);
    const auto expected = std::accumulate(values.begin(), values.end(), 0LL);
    return parallel_sum(values, 3) == expected && parallel_sum(values, 0) == expected &&
           parallel_sum({}, 4) == 0 && parallel_sum({7}, 100) == 7 &&
           parallel_sum({1, 2, 3, 4, 5}, 2) == 15;
}

int main() {
    d2x::check(run_case(), "Partitioning, local reduction, and performance");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
