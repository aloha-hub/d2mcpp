<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./12-crtp.html
[English]: ../en/templates/12-crtp.html

# 用派生类参数复用行为 - CRTP

字符串列与固定两格的列都要判断下标是否有效。奇异递归模板模式（CRTP）让派生类把自身作为模板实参传给基类。C++98 已具备这种模式所需的模板机制。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/crtp) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/12-crtp.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/12-crtp/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

两个类型各自知道长度，边界判断却完全相同。基类可以提供统一的 `contains`，让每个派生类只负责 `length`。

## 一、基础用法和场景

沿着 `Word : Bounds<Word>` 代入 `Derived`。当 `contains` 被调用时，基类成员把 `*this` 转回常量派生类引用，再调用它的 `length()`。这里不需要虚函数。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <cstddef>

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

int main() { return !run_case(); }
```

**推演结果**

长度 3 的单词允许下标 2，拒绝 3。空词连 0 也不接受。`Pair` 复用同一段判断，使用自己的固定长度 2。

## 二、真实案例 - MSVC STL `<xutility>`

[xutility · L3910-L3917](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xutility#L3910-L3917) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        _NODISCARD constexpr const _Derived& _Cast() const noexcept {
            static_assert(derived_from<_Derived, view_interface>,
                "view_interface's template argument D must derive from view_interface<D> "
                "(N4950 [view.interface.general]/2).");
            static_assert(view<_Derived>,
                "view_interface's template argument must model the view concept (N4950 [view.interface.general]/2).");
            return static_cast<const _Derived&>(*this);
        }
```

`view_interface` 的 `_Cast` 先用静态断言检查派生关系和视图要求，再执行同样的常量引用转换。

## 三、注意事项

向下转换要求基类子对象确实属于目标派生对象。这里用私有构造、析构和友元限制独立构造及切片。不要在基类构造时调用依赖尚未初始化成员的派生操作。

## 进阶实验 · 等派生类完整后再读取嵌套类型

日志和数值序列都需要截取前几项作预览。基类负责遍历和复制，派生类提供 `value_type`、`size()` 和 `read(i)`。想直接在基类里写 `using Item = typename Derived::value_type;`？先沿着 `Message` 的定义顺序走一遍。

1. 编译器读到 `Message : Preview<Message>`，需要实例化基类。此时 `Message` 仍不完整，连 `value_type` 的声明都还没读到。
2. 基类声明 `auto take(...) const` 时可以暂缓推导返回类型。C++14 允许普通函数使用这种写法。
3. 在 `run_case` 中调用 `m.take(2)` 时，成员函数体被实例化。此时 `Message::value_type` 已经可见，局部容器和返回类型都确定为 `std::vector<char>`。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <cstddef>
#include <string>
#include <type_traits>
#include <vector>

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

int main() { return !run_case(); }
```

**验证实例化时机。** 把 `using Item` 提到 `public:` 下一行，查看编译器指向的基类实例化位置。显式写成 `std::vector<typename Derived::value_type> take(...)` 也会把查询提前。`typename` 只能说明名字代表类型，无法让尚未声明的成员提前可见。

`Readings` 请求九项，第二个循环条件把读取限制在两项。预览复制了元素，因此修改原消息后，结果仍以 `'l'` 开头。若打算返回视图，就要重新约定源对象的生存期。

## 四、练习代码

- 0 - [让 Word 传入自身类型，在基类中恢复常量派生引用并检查下标上界。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/12-crtp/0.cpp)
- 1 - [让 take 推导返回类型，在函数体中取出元素类型并恢复常量派生引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/12-crtp/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/12-crtp/0.cpp`

```bash
d2x checker templates-12-crtp-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++20 的 `std::ranges::view_interface` 使用这种模式。下一节改用[策略对象](./13-policy-based-design.md)提供可替换行为。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
