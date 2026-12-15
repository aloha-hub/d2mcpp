import std;

template <auto N> struct Fixed { static constexpr auto value = N; };
template <typename... Ts> constexpr auto sum_all(Ts... xs) { return (xs + ... + 0); }
template <typename... Ts> constexpr bool all_true(Ts... xs) { return (xs && ...); }

struct Point { int x, y; };
struct alignas(16) Aligned { char c; };

constexpr long double operator""_kb(unsigned long long v) { return v * 1024.0L; }

int main() {
    std::pair<int, std::string> p{1, "a"};
    auto [id, name] = p;
    Fixed<42> f;
    static_assert(Fixed<42>::value == 42);
    constexpr int s = sum_all(1, 2, 3);
    static_assert(s == 6);
    static_assert(all_true(true, true));
    std::vector v{1, 2, 3};            // CTAD
    static_assert(sizeof(Aligned) == 16);
    auto raw = R"(C:\path\file)";
    auto lit = 2_KB;
    std::print("{} {} {} {} {} {}\n", id, name, raw, (double)lit, v.size(), sizeof(Aligned));
    return 0;
}
