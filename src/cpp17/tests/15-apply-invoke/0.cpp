// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/cpp17/tests/15-apply-invoke/0.cpp
// Exercise/练习: cpp17 | 15-apply-invoke | 统一调用 - apply 与 invoke
// Tips/提示: 保留原对象身份，分别展开参数并取得成员引用。
// Docs/文档: https://en.cppreference.com/w/cpp/utility/apply
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/15-apply-invoke.md
// Auto-Checker/自动检测命令: d2x checker cpp17-15-apply-invoke-0

// 1. 保留原对象身份，分别展开参数并取得成员引用。
import std;
import d2x;

struct Total {
    int sum = 0;
    int add(int x) { return sum += x; }
};

bool run_case() {
    Total t;
    auto args = std::make_tuple(std::D2X_YOUR_ANSWER(t), 5);
    int result = std::D2X_YOUR_ANSWER(&Total::add, args);
    auto& field = std::D2X_YOUR_ANSWER(&Total::sum, t);
    ++field;
    return result == 5 && t.sum == 6 && &field == &t.sum;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
