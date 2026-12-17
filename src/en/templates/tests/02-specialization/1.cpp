// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/templates/tests/02-specialization/1.cpp
// Exercise/练习: templates | 02-specialization | Resolve overlapping partial specializations
// Tips/提示: Match compact labels, readings with units and the intersection of those two rules.
// Docs/文档: https://en.cppreference.com/w/cpp/language/partial_specialization
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/02-specialization.md
// Auto-Checker/自动检测命令: d2x checker templates-02-specialization-1

// 1. Match compact labels, readings with units and the intersection of those two rules.
import std;
import d2x;

struct Full {};
struct Compact {};
template<class T> struct Metres { T value; };

template<class T, class Style>
struct Label {
    static std::string show(T n) { return "value=" + std::to_string(n); }
};

template<class T>
struct Label<D2X_YOUR_ANSWER> {
    static std::string show(T n) { return std::to_string(n); }
};

template<class T, class Style>
struct Label<D2X_YOUR_ANSWER> {
    static std::string show(Metres<T> m) {
        return "length=" + std::to_string(m.value) + " m";
    }
};

template<class T>
struct Label<D2X_YOUR_ANSWER> {
    static std::string show(Metres<T> m) {
        return std::to_string(m.value) + "m";
    }
};

bool run_case() {
    using ShortLabel = Label<Metres<int>, Compact>;
    static_assert(std::is_same<decltype(&ShortLabel::show),
                  std::string (*)(Metres<int>)>::value, "accept a tagged value");
    return Label<int, Full>::show(8) == "value=8"
        && Label<int, Compact>::show(8) == "8"
        && Label<Metres<int>, Full>::show({8}) == "length=8 m"
        && ShortLabel::show({8}) == "8m"
        && Label<Metres<long>, Compact>::show({0L}) == "0m";
}

int main() {
    d2x::check(run_case(), "label layout mismatch");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
