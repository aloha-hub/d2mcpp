// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/02-specialization/1.cpp
// CI and maintainers only. Start with the exercise above.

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
struct Label<T, Compact> {
    static std::string show(T n) { return std::to_string(n); }
};

template<class T, class Style>
struct Label<Metres<T>, Style> {
    static std::string show(Metres<T> m) {
        return "length=" + std::to_string(m.value) + " m";
    }
};

template<class T>
struct Label<Metres<T>, Compact> {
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
    return 0;
}
