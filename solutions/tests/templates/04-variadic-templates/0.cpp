// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/04-variadic-templates/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class... Sources>
std::array<std::size_t, sizeof...(Sources)>
lengths(const Sources&... sources) {
    return {{sources.size()...}};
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
    return 0;
}
