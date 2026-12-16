// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/11-typelist/0.cpp
// Exercise/练习: templates | 11-typelist | Type Lists and Concatenation
// Tips/提示: Compute the list length and join the packs while preserving order and duplicates.
// Docs/文档: https://en.cppreference.com/w/cpp/language/parameter_pack
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/11-typelist.md
// Auto-Checker/自动检测命令: d2x checker templates-11-typelist-0

// 1. Compute the list length and join the packs while preserving order and duplicates.
import std;
import d2x;

template<class... Fields>
struct Types {
    static constexpr std::size_t size = D2X_YOUR_ANSWER;
};

template<class Left, class Right>
struct Concat;

template<class... A, class... B>
struct Concat<Types<A...>, Types<B...>> {
    using type = D2X_YOUR_ANSWER;
};

struct Id;
struct Value;
struct Time;

bool run_case() {
    using Header = Types<Id, Time>;
    using Payload = Types<Value, Value>;
    using Row = Concat<Header, Payload>::type;
    static_assert(std::is_same<Row, Types<Id, Time, Value, Value>>::value, "keep order");
    static_assert(std::is_same<Concat<Types<>, Row>::type, Row>::value, "left identity");
    static_assert(std::is_same<Concat<Row, Types<>>::type, Row>::value, "right identity");
    return Row::size == 4 && Types<>::size == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
