// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/01-template-deduction/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T, std::size_t N>
T& last_sample(T (&samples)[N]) {
    return samples[N - 1];
}

bool run_case() {
    int row[] = {4, 7, 9};
    const short one[] = {8};
    static_assert(std::is_same<decltype(last_sample(one)), const short&>::value,
                  "preserve read-only access");
    last_sample(row) = 5;
    return row[0] == 4 && row[2] == 5 && last_sample(one) == 8
        && last_sample("abc") == '\0';
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
