// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/05-fold-expressions/0.cpp
//
// 用途: 仅给 CI 与维护者参考使用，不是教程入口。
// 教程练习入口: src/cpp17/tests/05-fold-expressions/0.cpp
//
// 教学要点:
//   1. `(xs + ... + 0)` 是二元折叠, 末尾的 0 让空包也能成立。
//   2. `((xs > 0) && ...)` 是一元右折叠, 空包结果为 true。
//   3. 逗号折叠 `(f(x), ...)` 用于按序产生副作用。

import std;
import d2x;


template<typename... Ts>
auto sum(Ts... xs) {
    return (xs + ... + 0);
}

template<typename... Ts>
bool all_positive(Ts... xs) {
    return ((xs > 0) && ...);
}

int main() {

    d2x::check_eq(sum(1, 2, 3), 6, "sum(1,2,3) == 6");
    d2x::check_eq(sum(1.5, 2.5), 4.0, "sum(1.5,2.5) == 4.0");
    d2x::check_eq(sum(), 0, "sum() == 0");

    d2x::check(all_positive(1, 2, 3), "all_positive(1,2,3)");
    d2x::check(!all_positive(1, -2, 3), "!all_positive(1,-2,3)");

    std::vector<int> printed;
    auto record = [&printed](auto x) { printed.push_back(static_cast<int>(x)); };
    (record(1), record(2), record(3));
    d2x::check_eq(printed.size(), 3u, "printed.size() == 3");

    std::vector<int> v;
    auto push_all = [&v](auto... xs) { (v.push_back(static_cast<int>(xs)), ...); };
    push_all(10, 20, 30);
    d2x::check_eq(v.size(), 3u, "v.size() == 3");
    d2x::check_eq(v[2], 30, "v[2] == 30");

    return 0;
}
