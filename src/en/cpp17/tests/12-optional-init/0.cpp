// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/cpp17/tests/12-optional-init/0.cpp
// Exercise/练习: cpp17 | 12-optional-init | Missing values, if initializers and optional
// Tips/提示: Distinguish a missing key from an explicit zero and apply the default only to the former.
// Docs/文档: https://en.cppreference.com/w/cpp/utility/optional
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/cpp17/12-optional-init.md
// Auto-Checker/自动检测命令: d2x checker cpp17-12-optional-init-0

// 1. Distinguish a missing key from an explicit zero and apply the default only to the former.
import std;
import d2x;

std::optional<int> find_limit(const std::map<std::string, int>& m,
                              const std::string& key) {
    if (auto it = m.find(key); D2X_YOUR_ANSWER) return it->second;
    return std::D2X_YOUR_ANSWER;
}

bool run_case() {
    const std::map<std::string, int> limits{{"retry", 0}};
    auto zero = find_limit(limits, "retry");
    auto absent = find_limit(limits, "delay");
    return zero && *zero == 0 && !absent
        && zero.value_or(5) == 0 && absent.D2X_YOUR_ANSWER(5) == 5;
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
