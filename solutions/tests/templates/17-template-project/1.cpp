// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/17-template-project/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

struct Overflow {
    std::size_t column, limit, actual;
};

template<std::size_t... Widths>
struct Export {
    static_assert(sizeof...(Widths) <= 32 && ((Widths <= 200) && ...));
    using Cells = std::array<std::string_view, sizeof...(Widths)>;
    using Result = std::variant<std::string, Overflow>;

    static Result format(const Cells& cells) {
        std::string row;
        std::size_t i = 0;
        Overflow error{};
        [[maybe_unused]] auto append = [&](std::size_t width) {
            auto text = cells[i];
            if (text.size() > width) {
                error = {i, width, text.size()};
                return false;
            }
            row.append(text);
            row.append(width - text.size(), ' ');
            ++i;
            return true;
        };
        if ((append(Widths) && ...)) return row;
        return error;
    }
};

bool run_case() {
    using Line = Export<2, 0, 3>;
    static_assert(std::variant_size_v<Line::Result> == 2);
    const auto good = Line::format({"A", "", "123"});
    const auto first = Line::format({"ABC", "x", "1234"});
    const auto middle = Line::format({"B", "x", "1234"});
    const auto last = Line::format({"CD", "", "1234"});
    const auto empty = Export<>::format({});
    const auto* a = std::get_if<Overflow>(&first);
    const auto* b = std::get_if<Overflow>(&middle);
    const auto* c = std::get_if<Overflow>(&last);
    const auto* text = std::get_if<std::string>(&good);
    const auto* zero = std::get_if<std::string>(&empty);
    return text && *text == "A 123" && zero && zero->empty()
        && a && a->column == 0 && a->limit == 2 && a->actual == 3
        && b && b->column == 1 && b->limit == 0 && b->actual == 1
        && c && c->column == 2 && c->limit == 3 && c->actual == 4;
}

int main() {
    d2x::check(run_case(), "first overflow or completed row mismatch");
    return 0;
}
