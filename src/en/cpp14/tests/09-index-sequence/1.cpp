// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp14/tests/09-index-sequence/1.cpp
// Exercise/练习: cpp14 | 09-index-sequence | Argument position and evaluation order
// Tips/提示: Visit heterogeneous columns in order and mutate each original field, including the empty case.
// Docs/文档: https://en.cppreference.com/w/cpp/language/pack
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp14/09-index-sequence.md
// Auto-Checker/自动检测命令: d2x checker cpp14-09-index-sequence-1

// 1. Visit heterogeneous columns in order and mutate each original field, including the empty case.
import std;
import d2x;

template<class Tuple, class F, std::size_t... I>
void visit(Tuple& t, F& fn, std::index_sequence<I...>) {
    int ordered[] = {0, (D2X_YOUR_ANSWER, 0)...};
    (void)ordered;
}

template<class... T, class F>
void audit(std::tuple<T...>& t, F& fn) {
    visit(t, fn, std::D2X_YOUR_ANSWER{});
}

bool run_case() {
    auto fields = std::make_tuple(12, 3L, 9u);
    std::string trace;
    auto log = [&](auto& x) {
        trace += std::to_string(x) + "/";
        ++x;
    };
    audit(fields, log);
    std::tuple<> empty;
    audit(empty, log);
    return trace == "12/3/9/" && fields == std::make_tuple(13, 4L, 10u);
}

int main() {
    d2x::check(run_case(), "expected 12/3/9/ and a single increment of each original field");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
