// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/12-crtp/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

template<class Derived>
class Preview {
    friend Derived;
    Preview() = default;
    Preview(const Preview&) = default;
    ~Preview() = default;
public:
    auto take(std::size_t limit) const {
        using Item = typename Derived::value_type;
        const auto& source = static_cast<const Derived&>(*this);
        std::vector<Item> result;
        for (std::size_t i = 0; i < limit && i < source.size(); ++i)
            result.push_back(source.read(i));
        return result;
    }
};

struct Message : Preview<Message> {
    using value_type = char;
    std::string text;
    explicit Message(std::string s) : text(s) {}
    std::size_t size() const { return text.size(); }
    char read(std::size_t i) const { return text[i]; }
};

struct Readings : Preview<Readings> {
    using value_type = short;
    short data[2];
    Readings() : data{4, 9} {}
    std::size_t size() const { return 2; }
    short read(std::size_t i) const { return data[i]; }
};

bool run_case() {
    Message m("log");
    const Readings r;
    auto chars = m.take(2);
    auto nums = r.take(9);
    static_assert(std::is_same<decltype(chars), std::vector<char>>::value, "text");
    static_assert(std::is_same<decltype(nums), std::vector<short>>::value, "samples");
    m.text[0] = 'X';
    return chars == std::vector<char>{'l', 'o'} && nums == std::vector<short>{4, 9}
        && r.take(0).empty() && Message("").take(3).empty();
}

int main() {
    d2x::check(run_case(), "preview type or contents mismatch");
    return 0;
}
