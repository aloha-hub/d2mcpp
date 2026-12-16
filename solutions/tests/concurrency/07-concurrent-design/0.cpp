// Reference solution: src/concurrency/tests/07-concurrent-design/0.cpp
// license: Apache-2.0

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
        const auto end = begin + block + (i < extra ? 1 : 0);
        partials.push_back(std::async(std::launch::async, [&, begin, end] {
            return std::accumulate(values.begin() + begin, values.begin() + end, 0LL);
        }));
    }
    long long total = 0;
    for (auto& partial : partials) total += partial.get();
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
    return 0;
}
