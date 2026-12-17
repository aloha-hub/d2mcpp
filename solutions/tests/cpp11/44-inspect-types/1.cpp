// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/44-inspect-types/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Record { int id; };

template<class T>
auto read_id(T& row) -> decltype((row.id)) {
    return row.id;
}

bool run_case() {
    Record row{7};
    const Record& frozen = row;
    static_assert(std::is_same<decltype(frozen.id), int>::value,
                  "declared member type");
    static_assert(std::is_same<decltype(read_id(frozen)), const int&>::value,
                  "preserve const");
    static_assert(std::is_same<decltype(read_id(row)), int&>::value,
                  "preserve lvalue");
    int backup = read_id(row);
    read_id(row) = 9;
    return &read_id(frozen) == &row.id && backup == 7 && frozen.id == 9;
}

int main() {
    d2x::check(run_case(), "read_id must alias the original field and preserve const");
    return 0;
}
