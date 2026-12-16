// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/11-typelist/0.cpp
// Exercise/练习: templates | 11-typelist | 类型列表与拼接 - Typelist
// Tips/提示: 计算列表长度，拼接两个类型包并保留顺序与重复项。
// Docs/文档: https://en.cppreference.com/w/cpp/language/parameter_pack
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/11-typelist.md
// Auto-Checker/自动检测命令: d2x checker templates-11-typelist-0

// 1. 计算列表长度，拼接两个类型包并保留顺序与重复项。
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
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
