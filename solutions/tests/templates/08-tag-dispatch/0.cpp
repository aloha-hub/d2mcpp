// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/08-tag-dispatch/0.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Distance {
    std::ptrdiff_t count;
    bool jumped;
};

template<class It>
Distance measure(It first, It last, std::input_iterator_tag) {
    std::ptrdiff_t n = 0;
    while (first != last) {
        ++first;
        ++n;
    }
    return {n, false};
}

template<class It>
Distance measure(It first, It last, std::random_access_iterator_tag) {
    return {last - first, true};
}

template<class It>
Distance measure(It first, It last) {
    using Tag = typename std::iterator_traits<It>::iterator_category;
    return measure(first, last, Tag{});
}

bool run_case() {
    int a[] = {2, 4, 6};
    std::list<int> b{1, 3};
    auto fast = measure(a, a + 3);
    auto slow = measure(b.begin(), b.end());
    auto empty = measure(b.end(), b.end());
    return fast.jumped && fast.count == 3 && !slow.jumped && slow.count == 2
        && !empty.jumped && empty.count == 0;
}

int main() {
    d2x::check(run_case(), "run_case()");
    return 0;
}
