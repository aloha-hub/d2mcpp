// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp17/tests/15-apply-invoke/1.cpp
// Exercise/练习: cpp17 | 15-apply-invoke | Move a payload while preserving receiver identity
// Tips/提示: Deliver a unique payload exactly once and update the original inbox.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/apply
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/15-apply-invoke.md
// Auto-Checker/自动检测命令: d2x checker cpp17-15-apply-invoke-1

// 1. Deliver a unique payload exactly once and update the original inbox.
import std;
import d2x;

struct Inbox {
    int sum = 0;
    int accept(std::unique_ptr<int> payload) {
        if (!payload) return -1;
        sum += *payload;
        return sum;
    }
};

bool run_case() {
    Inbox box;
    auto args = std::make_tuple(D2X_YOUR_ANSWER, std::make_unique<int>(8));
    using Bundle = decltype(args);
    static_assert(std::is_same_v<std::tuple_element_t<0, Bundle>, Inbox&>);
    static_assert(!std::is_copy_constructible_v<Bundle>);
    auto deliver = &Inbox::accept;
    int first = std::apply(deliver, D2X_YOUR_ANSWER);
    if (first != 8 || box.sum != 8 || std::get<1>(args)) return false;
    return std::apply(deliver, std::move(args)) == -1 && box.sum == 8;
}

int main() {
    d2x::check(run_case(), "preserve receiver identity and transfer the payload exactly once");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
