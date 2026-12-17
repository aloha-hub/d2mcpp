// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp17/tests/15-apply-invoke/1.cpp
// CI and maintainers only. Start with the exercise above.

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
    auto args = std::make_tuple(std::ref(box), std::make_unique<int>(8));
    using Bundle = decltype(args);
    static_assert(std::is_same_v<std::tuple_element_t<0, Bundle>, Inbox&>);
    static_assert(!std::is_copy_constructible_v<Bundle>);
    auto deliver = &Inbox::accept;
    int first = std::apply(deliver, std::move(args));
    if (first != 8 || box.sum != 8 || std::get<1>(args)) return false;
    return std::apply(deliver, std::move(args)) == -1 && box.sum == 8;
}

int main() {
    d2x::check(run_case(), "preserve receiver identity and transfer the payload exactly once");
    return 0;
}
