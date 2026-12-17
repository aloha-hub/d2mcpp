<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./17-template-project.html
[English]: ../en/templates/17-template-project.html

# 综合项目 - 定宽报表生成器

把传感器代号、读数和状态拼成一条可交付的记录。列宽、对齐方向和填充字符由类型决定，文本在运行期传入。项目使用 C++17 折叠表达式和 `std::optional`。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/fold) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/17-template-project.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/17-template-project/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

对调用者而言，一行记录必须完整。若第二列超长，不能泄露已经写好的第一列。把行缓冲区留在函数内部，让成功结果和失败状态通过返回类型区分。

## 一、基础用法和场景

先实现 `Field`，在做无符号减法之前检查长度，再根据对齐策略选择填充位置。然后把字段类型组成 `Report`，将列数写进输入类型，用加法折叠求总宽。最后用逻辑与折叠按顺序写入，任意一次失败都会短路。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

enum class Align { left, right };

template<std::size_t Width, Align Side = Align::left, char Pad = ' '>
struct Field {
    static_assert(Width <= 200);
    static constexpr std::size_t width = Width;

    static bool write(std::string& out, std::string_view text) {
        if (text.size() > Width) return false;
        auto gap = Width - text.size();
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
    static constexpr std::size_t width = (std::size_t{0} + ... + Fields::width);

    static std::optional<std::string> format(const Input& cells) {
        std::string row;
        row.reserve(width);
        std::size_t i = 0;
        if (!(Fields::write(row, cells[i++]) && ...)) return std::nullopt;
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

int main() { return !run_case(); }
```

**推演结果**

第一条记录按列拆开是 `"A   "`、`"007"`、`"ok"`，总宽 9。第二条验证恰好填满和空文本。第三条的第二列需要 4 个位置，返回空的 `optional`。零宽字段成功生成的空字符串仍然是有值的结果。

## 二、真实案例 - MSVC STL `<ranges>`

[ranges · L7091-L7097](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/ranges#L7091-L7097) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    template <class _CallbackType>
    constexpr auto _Tuple_for_each_closure(_CallbackType& _Callback) noexcept {
        return [&_Callback]<class... _ViewTupleTypes>(_ViewTupleTypes&&... _View_tuples) noexcept(
                   noexcept(((void) (_STD invoke(_Callback, _STD forward<_ViewTupleTypes>(_View_tuples))), ...))) {
            ((void) (_STD invoke(_Callback, _STD forward<_ViewTupleTypes>(_View_tuples))), ...);
        };
    }
```

标准库辅助函数用逗号折叠逐项执行回调。报表选用内建逻辑与，同样保证从左到右，还能在失败时停止。试在第三列添加计数，验证超长的第二列会阻止后续调用。

## 三、注意事项

宽度按 `char` 单元计算，示例采用 ASCII，不负责 Unicode 显示宽度。`string_view` 只在调用期间借用文本。输入数组的长度固定，但缺少的聚合初始化项会成为空视图。若某列必填，可在字段策略里增加非空检查。

## 进阶实验 · 报告第一个超长字段

批量导出失败时，操作员要知道该改哪一列。这里统一采用左对齐、空格填充，把项目的返回值改成 C++17 的 `std::variant`。成功时交付完整字符串，超长时给出从 0 开始的列号、允许长度和实际长度。错误对象只保存数字，可以独立于输入文本使用。

`i` 记录已经成功追加的列数。一次调用开始时，它也刚好是当前列下标。对 `Export<2, 0, 3>`，一元右折叠展开为 `append(2) && (append(0) && append(3))`。内建逻辑与先求左侧的值，遇到 `false` 就停止。

| 输入 | 实际尝试的列宽 | 返回值 |
| --- | --- | --- |
| `"A", "", "123"` | 2、0、3 | `"A 123"` |
| `"ABC", "x", "1234"` | 2 | `Overflow{0, 2, 3}` |
| `"B", "x", "1234"` | 2、0 | `Overflow{1, 0, 1}` |

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>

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

int main() { return !run_case(); }
```

**定位错位的列号。** 若把成功分支的 `++i` 移到读取处，写成 `cells[i++]`，失败时记录的就成了下一列。若改用一元逗号折叠，非空包会继续处理后面的字段，空包则产生无法用作条件的 `void`。用首列和中间列同时超长的输入分别检查列号与实际长度。

还有两个不同的空输入。零宽字段照样占用一个下标，只能接收空文本。`Export<>` 则没有任何字段，空包的 `&&` 折叠结果是 `true`，因此得到成功的空字符串。局部 `row` 在失败时直接销毁，调用者拿不到半行数据。

## 四、练习代码

- 0 - [先验证宽度并计算填充量，再折叠总宽与逐列写入结果，确保超长时整行失败。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/17-template-project/0.cpp)
- 1 - [用 variant 返回整行或超长信息，用逻辑与折叠停在第一个失败的字段。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/17-template-project/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/17-template-project/0.cpp`

```bash
d2x checker templates-17-template-project-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

回看[类型列表](./11-typelist.md)、[策略对象](./13-policy-based-design.md)与[列偏移](./16-compile-time-computation.md)。还可以把字段策略与错误报告结合起来，让必填列区分内容缺失和文本超长。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
