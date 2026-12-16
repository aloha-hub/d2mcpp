// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/45-dependent-names/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
struct Field {
    using value_type = T;
    T value;
    template<class U> U read() const { return static_cast<U>(value); }
};

template<class F>
long decode(const F& field) {
    typename F::value_type raw = field.value;
    return raw > 0 ? field.template read<long>() : 0L;
}

bool run_case() {
    return decode(Field<int>{-1}) == 0 && decode(Field<short>{9}) == 9;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
