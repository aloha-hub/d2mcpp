// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/46-tag-dispatch/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

int resolve(int id, std::true_type) { return id; }
int resolve(const std::string& s, std::false_type) {
    return s == "blue" ? 7 : -1;
}

template<class T>
int lookup(T&& x) {
    using Plain = typename std::decay<T>::type;
    using Tag = typename std::is_integral<Plain>::type;
    return resolve(std::forward<T>(x), Tag{});
}

bool run_case() {
    const short id = 3;
    return lookup(id) == 3 && lookup(9) == 9
        && lookup("blue") == 7 && lookup(std::string("red")) == -1;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
