// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/projects/tests/02-tuple/1.cpp
// Exercise/练习: projects | 02-tuple | 什么时候能按类型取一列？
// Tips/提示: 统计类型出现次数，约束重载并沿递归路径保留元素引用。
// Docs/文档: https://en.cppreference.com/w/cpp/types/enable_if
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/02-tuple.md
// Auto-Checker/自动检测命令: d2x checker projects-02-tuple-1

// 1. 统计类型出现次数，约束重载并沿递归路径保留元素引用。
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
        D2X_YOUR_ANSWER;
};

template<class Key, class Row,
         std::enable_if_t<Matches<Key, std::decay_t<Row>>::count D2X_YOUR_ANSWER, int> = 0>
decltype(auto) column(Row&& row) {
    if constexpr (std::is_same_v<Key, decltype(row.head)>)
        return D2X_YOUR_ANSWER;
    else
        return column<Key>(D2X_YOUR_ANSWER);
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
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
