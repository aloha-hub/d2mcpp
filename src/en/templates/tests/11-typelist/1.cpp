// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/11-typelist/1.cpp
// Exercise/练习: templates | 11-typelist | Find the first matching column
// Tips/提示: Compute the first match recursively, use the column count for absence and check the index before taking an address.
// Docs/文档: https://en.cppreference.com/w/cpp/language/parameter_pack
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/11-typelist.md
// Auto-Checker/自动检测命令: d2x checker templates-11-typelist-1

// 1. Compute the first match recursively, use the column count for absence and check the index before taking an address.
import std;
import d2x;

template<class... Ts> struct Schema {};

template<class Key, class List> struct First;

template<class Key>
struct First<Key, Schema<>> : std::integral_constant<std::size_t, D2X_YOUR_ANSWER> {};

template<class Key, class... Tail>
struct First<Key, Schema<D2X_YOUR_ANSWER>>
    : std::integral_constant<std::size_t, 0> {};

template<class Key, class Head, class... Tail>
struct First<Key, Schema<Head, Tail...>>
    : std::integral_constant<std::size_t, D2X_YOUR_ANSWER> {};

template<class Key, class... Fields>
std::string* lookup(Schema<Fields...>, std::array<std::string, sizeof...(Fields)>& row) {
    constexpr auto i = First<Key, Schema<Fields...>>::value;
    return D2X_YOUR_ANSWER ? &row[i] : nullptr;
}

struct Sensor;
struct Time;
struct Value;
struct Unit;

bool run_case() {
    using Row = Schema<Sensor, Value, Value, Time>;
    static_assert(First<Sensor, Row>::value == 0, "head");
    static_assert(First<Value, Row>::value == 1, "first occurrence");
    static_assert(First<Time, Row>::value == 3, "last");
    static_assert(First<Unit, Row>::value == 4, "one past the end");
    static_assert(First<Unit, Schema<>>::value == 0, "empty schema");
    std::array<std::string, 4> row{{"A", "5", "6", "noon"}};
    std::array<std::string, 0> empty{};
    auto cell = lookup<Value>(Row{}, row);
    if (cell != &row[1]) return false;
    *cell = "8";
    return row[1] == "8" && row[2] == "6" && !lookup<Unit>(Row{}, row)
        && !lookup<Sensor>(Schema<>{}, empty);
}

int main() {
    d2x::check(run_case(), "first column or missing field mismatch");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
