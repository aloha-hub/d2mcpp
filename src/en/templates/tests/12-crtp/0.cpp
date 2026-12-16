// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/12-crtp/0.cpp
// Exercise/练习: templates | 12-crtp | Sharing Behavior with CRTP
// Tips/提示: Pass Word to its base, recover a const derived reference and check the exclusive upper bound.
// Docs/文档: https://en.cppreference.com/w/cpp/language/crtp
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/12-crtp.md
// Auto-Checker/自动检测命令: d2x checker templates-12-crtp-0

// 1. Pass Word to its base, recover a const derived reference and check the exclusive upper bound.
import std;
import d2x;

template<class Derived>
class Bounds {
    friend Derived;
    Bounds() = default;
    Bounds(const Bounds&) = default;
    ~Bounds() = default;
public:
    bool contains(unsigned i) const {
        const auto& self = D2X_YOUR_ANSWER;
        return D2X_YOUR_ANSWER;
    }
};

struct Word : Bounds<D2X_YOUR_ANSWER> {
    std::string text;
    explicit Word(std::string s) : text(s) {}
    std::size_t length() const { return text.size(); }
};

struct Pair : Bounds<Pair> {
    Pair() {}
    unsigned length() const { return 2; }
};

bool run_case() {
    const Word word("abc");
    return word.contains(2) && !word.contains(3) && !Word("").contains(0)
        && Pair().contains(1) && !Pair().contains(2);
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. Remove after all checks pass.
    return 0;
}
