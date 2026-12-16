// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/10-template-recursion/0.cpp
// Exercise/练习: templates | 10-template-recursion | Recursive Templates for Array Shapes
// Tips/提示: Obtain the scalar type from the inner Shape and multiply the cell count by this dimension.
// Docs/文档: https://en.cppreference.com/w/cpp/types/remove_all_extents
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/10-template-recursion.md
// Auto-Checker/自动检测命令: d2x checker templates-10-template-recursion-0

// 1. Obtain the scalar type from the inner Shape and multiply the cell count by this dimension.
import std;
import d2x;

template<class T>
struct Shape {
    using scalar = T;
    static constexpr std::size_t cells = 1;
};

template<class T, std::size_t N>
struct Shape<T[N]> {
    using scalar = D2X_YOUR_ANSWER;
    static constexpr std::size_t cells = D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
