// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/08-tag-dispatch/0.cpp
// Exercise/练习: templates | 08-tag-dispatch | Dispatch by Iterator Category
// Tips/提示: Extract the iterator category, pass a tag object and complete the random-access path.
// Docs/文档: https://en.cppreference.com/w/cpp/iterator/iterator_tags
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/08-tag-dispatch.md
// Auto-Checker/自动检测命令: d2x checker templates-08-tag-dispatch-0

// 1. Extract the iterator category, pass a tag object and complete the random-access path.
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
    return {D2X_YOUR_ANSWER, true};
}

template<class It>
Distance measure(It first, It last) {
    using Tag = D2X_YOUR_ANSWER;
    return measure(first, last, D2X_YOUR_ANSWER);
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
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
