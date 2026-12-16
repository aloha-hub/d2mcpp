// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/12-optional-init/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

std::optional<int> find_limit(const std::map<std::string, int>& m,
                              const std::string& key) {
    if (auto it = m.find(key); it != m.end()) return it->second;
    return std::nullopt;
}

bool run_case() {
    const std::map<std::string, int> limits{{"retry", 0}};
    auto zero = find_limit(limits, "retry");
    auto absent = find_limit(limits, "delay");
    return zero && *zero == 0 && !absent
        && zero.value_or(5) == 0 && absent.value_or(5) == 5;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
