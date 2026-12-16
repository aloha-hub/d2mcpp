// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/17-template-project/0.cpp
// Exercise/练习: templates | 17-template-project | 综合项目 - 定宽报表生成器
// Tips/提示: 先验证宽度并计算填充量，再折叠总宽与逐列写入结果，确保超长时整行失败。
// Docs/文档: https://en.cppreference.com/w/cpp/language/fold
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/17-template-project.md
// Auto-Checker/自动检测命令: d2x checker templates-17-template-project-0

// 1. 先验证宽度并计算填充量，再折叠总宽与逐列写入结果，确保超长时整行失败。
import std;
import d2x;

enum class Align { left, right };

template<std::size_t Width, Align Side = Align::left, char Pad = ' '>
struct Field {
    static_assert(Width <= 200);
    static constexpr std::size_t width = Width;

    static bool write(std::string& out, std::string_view text) {
        if (D2X_YOUR_ANSWER) return false;
        auto gap = D2X_YOUR_ANSWER;
        if constexpr (Side == Align::right) out.append(gap, Pad);
        out.append(text);
        if constexpr (Side == Align::left) out.append(gap, Pad);
        return true;
    }
};

template<class... Fields>
struct Report {
    static_assert(sizeof...(Fields) <= 32);
    using Input = std::array<std::string_view, sizeof...(Fields)>;
    static constexpr std::size_t width = D2X_YOUR_ANSWER;

    static std::optional<std::string> format(const Input& cells) {
        std::string row;
        row.reserve(width);
        std::size_t i = 0;
        if (!(D2X_YOUR_ANSWER)) return std::nullopt;
        return row;
    }
};

bool run_case() {
    using Line = Report<Field<4>, Field<3, Align::right, '0'>, Field<2>>;
    static_assert(Line::width == 9);
    auto a = Line::format({"A", "7", "ok"});
    auto b = Line::format({"BETA", "123", ""});
    auto bad = Line::format({"A", "1234", "x"});
    auto zero = Report<Field<0>>::format({""});
    return a && *a == "A   007ok" && b && *b == "BETA123  "
        && !bad && zero && zero->empty() && !Report<Field<0>>::format({"x"});
}

int main() {
    d2x::check(run_case(), "run_case()");
    d2x::wait(); // 2. 全部通过后删除本行。
    return 0;
}
