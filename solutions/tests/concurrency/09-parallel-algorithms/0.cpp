// Reference solution: src/concurrency/tests/09-parallel-algorithms/0.cpp
// license: Apache-2.0

import std;
import d2x;

long long reduce_values(const std::vector<int>& values) {
    return std::reduce(values.begin(), values.end(), 0LL);
}

bool run_case() {
    const std::vector<int> values{1, -2, 3, 4, 5};
    return reduce_values(values) == 11 && reduce_values({}) == 0 &&
           reduce_values({7}) == 7;
}

int main() {
    d2x::check(run_case(), "Execution policies and parallel reduction");
    return 0;
}
