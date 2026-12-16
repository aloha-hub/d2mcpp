// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/04-variadic-templates/0.cpp
// Exercise/练习: templates | 04-variadic-templates | 可变参数模板 - Variadic templates
// Tips/提示: 用参数包长度确定返回类型，在初始化列表中逐项展开 size 调用。
// Docs/文档: https://en.cppreference.com/w/cpp/language/parameter_pack
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/04-variadic-templates.md
// Auto-Checker/自动检测命令: d2x checker templates-04-variadic-templates-0

// 1. 用参数包长度确定返回类型，在初始化列表中逐项展开 size 调用。
import std;
import d2x;

template<class... Sources>
std::array<std::size_t, D2X_YOUR_ANSWER>
lengths(const Sources&... sources) {
    return {{D2X_YOUR_ANSWER}};
}

bool run_case() {
    std::string word = "sun";
    std::vector<int> ids{9, 4};
    std::array<int, 0> none{};
    auto sizes = lengths(word, ids, none);
    return sizes.size() == 3 && sizes[0] == 3 && sizes[1] == 2 && sizes[2] == 0
        && lengths().empty() && lengths(ids)[0] == 2;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
