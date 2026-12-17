// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/12-crtp/1.cpp
// Exercise/练习: templates | 12-crtp | Wait for a complete derived type
// Tips/提示: Deduce the result of take and recover both the element type and a const derived reference inside its body.
// Docs/文档: https://en.cppreference.com/w/cpp/language/crtp
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/12-crtp.md
// Auto-Checker/自动检测命令: d2x checker templates-12-crtp-1

// 1. Deduce the result of take and recover both the element type and a const derived reference inside its body.
import std;
import d2x;

template<class Derived>
class Preview {
    friend Derived;
    Preview() = default;
    Preview(const Preview&) = default;
    ~Preview() = default;
public:
    D2X_YOUR_ANSWER take(std::size_t limit) const {
        using Item = D2X_YOUR_ANSWER;
        const auto& source = D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
