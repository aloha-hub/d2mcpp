// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/10-template-recursion/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class T>
struct Shape {
    using scalar = T;
    static constexpr std::size_t cells = 1;
};

template<class T, std::size_t N>
struct Shape<T[N]> {
    using scalar = typename Shape<T>::scalar;
    static constexpr std::size_t cells = N * Shape<T>::cells;
};

bool run_case() {
    using Grid = const short[2][3][4];
    static_assert(std::is_same<Shape<Grid>::scalar, const short>::value, "keep const");
    static_assert(Shape<Grid>::cells == 24, "multiply all dimensions");
    return Shape<int>::cells == 1 && Shape<int[5]>::cells == 5
        && Shape<int*[2]>::cells == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
