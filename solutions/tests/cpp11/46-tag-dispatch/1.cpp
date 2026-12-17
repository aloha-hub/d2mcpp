// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/cpp11/tests/46-tag-dispatch/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Cost { std::ptrdiff_t length; int increments; };

template<class It>
Cost measure(It first, It last, std::input_iterator_tag) {
    Cost c{0, 0};
    for (; first != last; ++first) { ++c.length; ++c.increments; }
    return c;
}

template<class It>
Cost measure(It first, It last, std::random_access_iterator_tag) {
    return {last - first, 0};
}

template<class It>
Cost distance_cost(It first, It last) {
    using Category = typename std::iterator_traits<It>::iterator_category;
    return measure(first, last, Category{});
}

bool run_case() {
    const std::vector<int> v{2, 3, 5};
    const std::forward_list<int> f{2, 3, 5};
    auto a = distance_cost(v.begin(), v.end());
    auto b = distance_cost(f.begin(), f.end());
    auto c = distance_cost(f.end(), f.end());
    int raw[] = {3, 4};
    auto d = distance_cost(raw, raw + 2);
    return a.length == 3 && a.increments == 0
        && b.length == 3 && b.increments == 3
        && c.length == 0 && c.increments == 0
        && d.length == 2 && d.increments == 0;
}

int main() {
    d2x::check(run_case(), "check both distance and increment count");
    return 0;
}
