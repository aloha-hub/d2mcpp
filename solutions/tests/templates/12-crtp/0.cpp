// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/12-crtp/0.cpp
// CI and maintainers only. Start with the exercise above.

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
        const auto& self = static_cast<const Derived&>(*this);
        return i < self.length();
    }
};

struct Word : Bounds<Word> {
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
    return 0;
}
