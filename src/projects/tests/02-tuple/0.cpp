// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/projects/tests/02-tuple/0.cpp
// Exercise/练习: projects | 02-tuple | 手写 Tuple - 按索引访问与引用保留
// Tips/提示: 展开尾参数包，转发元组和工厂参数，保留成员引用。
// Docs/文档: https://en.cppreference.com/w/cpp/utility/tuple
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/02-tuple.md
// Auto-Checker/自动检测命令: d2x checker projects-02-tuple-0

// 1. 展开尾参数包，转发元组和工厂参数，保留成员引用。
import std;
import d2x;

template<class... T> struct Tuple;

template<> struct Tuple<> {
    static constexpr std::size_t size = 0;
};

template<class Head, class... Tail>
struct Tuple<Head, Tail...> {
    static constexpr std::size_t size = 1 + sizeof...(Tail);
    Head head;
    Tuple<Tail...> tail;

    explicit Tuple(Head first, Tail... rest)
        : head(std::move(first)), tail(D2X_YOUR_ANSWER) {}
};

template<std::size_t I, class T>
decltype(auto) at(T&& t) {
    static_assert(I < std::decay_t<T>::size, "index out of bounds");
    if constexpr (I == 0)
        return D2X_YOUR_ANSWER;
    else
        return D2X_YOUR_ANSWER;
}

template<class... A>
auto pack(A&&... a) {
    return Tuple<std::decay_t<A>...>(D2X_YOUR_ANSWER);
}

bool run_case() {
    auto empty = pack();
    static_assert(decltype(empty)::size == 0);
    int n = 5;
    auto row = pack(n, 6, std::make_unique<int>(7));
    const auto& view = row;
    static_assert(decltype(row)::size == 3);
    static_assert(std::is_same_v<decltype(at<1>(row)), int&>);
    static_assert(std::is_same_v<decltype(at<1>(view)), const int&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(row))), int&&>);
    static_assert(std::is_same_v<decltype(at<1>(std::move(view))), const int&&>);
    at<0>(row) = 10;
    auto owner = at<2>(std::move(row));
    return n == 5 && at<0>(view) == 10 && at<1>(row) == 6
        && owner && *owner == 7 && !at<2>(row);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
