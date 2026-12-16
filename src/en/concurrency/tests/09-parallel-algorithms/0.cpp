// d2mcpp | concurrency | 09-parallel-algorithms | Execution policies and parallel reduction
// license: Apache-2.0
// Docs: https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/concurrency/09-parallel-algorithms.md
// Check: d2x checker concurrency-09-parallel-algorithms-0
// Book: C++ Concurrency in Action, Second Edition, chapter 10.
// Newly written teaching example; review lifetime and synchronization contracts.

import std;
import d2x;

long long reduce_values(const std::vector<int>& values) {
    return std::reduce(values.begin(), values.end(), D2X_YOUR_ANSWER);
}

bool run_case() {
    const std::vector<int> values{1, -2, 3, 4, 5};
    return reduce_values(values) == 11 && reduce_values({}) == 0 &&
           reduce_values({7}) == 7;
}

int main() {
    d2x::check(run_case(), "Execution policies and parallel reduction");
    d2x::wait(); // Remove after completing this exercise.
    return 0;
}
