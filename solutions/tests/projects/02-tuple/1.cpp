// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/02-tuple/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class... T> struct Tuple;
template<> struct Tuple<> {};
template<class H, class... T> struct Tuple<H, T...> {
    H head;
    Tuple<T...> tail;
};

template<class Key, class Row> struct Matches;
template<class Key, class... T>
struct Matches<Key, Tuple<T...>> {
    static constexpr std::size_t count =
        (std::size_t{0} + ... + std::is_same_v<Key, T>);
};

template<class Key, class Row,
         std::enable_if_t<Matches<Key, std::decay_t<Row>>::count == 1, int> = 0>
decltype(auto) column(Row&& row) {
    if constexpr (std::is_same_v<Key, decltype(row.head)>)
        return (std::forward<Row>(row).head);
    else
        return column<Key>(std::forward<Row>(row).tail);
}

// Detect whether overload resolution can form column<Key>(row).
template<class Key, class Row, class = void>
struct HasColumn : std::false_type {};
template<class Key, class Row>
struct HasColumn<Key, Row, std::void_t<decltype(column<Key>(std::declval<Row>()))>>
    : std::true_type {};

bool run_case() {
    using P = std::unique_ptr<int>;
    using Row = Tuple<int, int, P>;
    static_assert(!HasColumn<int, Tuple<>&>::value);
    static_assert(!HasColumn<int, Row&>::value);
    static_assert(!HasColumn<long, Row&>::value);
    static_assert(HasColumn<P, Row&>::value);
    Row row{1, {2, {std::make_unique<int>(3), {}}}};
    const auto& view = row;
    static_assert(std::is_same_v<decltype(column<P>(view)), const P&>);
    static_assert(std::is_same_v<decltype(column<P>(std::move(row))), P&&>);
    auto& slot = column<P>(row);
    if (!slot) return false;
    *slot = 9;
    auto owner = column<P>(std::move(row));
    return owner && *owner == 9 && !slot && row.head == 1 && row.tail.head == 2;
}

int main() {
    d2x::check(run_case(), "type lookup must be unique and preserve the stored owner");
    return 0;
}
