<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./02-specialization.html
[English]: ../en/templates/02-specialization.html

# 全特化与偏特化 - Specialization

报表把标量映射到一列，数组映射到多列，但约定 `char[4]` 表示单个标识符。用 C++98 已支持的类模板特化表达这三条规则。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/partial_specialization) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/02-specialization.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/02-specialization/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

普通类型只需要一个默认值。数组需要从类型中拆出长度，固定格式的标识符又有自己的解释。分别写出可匹配的类型模式，读者就能看清每条规则的适用范围。

## 一、基础用法和场景

先写主模板，再用 `T[N]` 偏特化已知界数组。此时元素类型和长度仍然可变。全特化以 `template<>` 开头，所有参数都已确定。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>

template<class T>
struct Columns { static constexpr std::size_t count = 1; };

template<class T, std::size_t N>
struct Columns<T[N]> { static constexpr std::size_t count = N; };

template<>
struct Columns<char[4]> { static constexpr std::size_t count = 1; };

bool run_case() {
    static_assert(Columns<int[4]>::count == 4, "four independent samples");
    static_assert(Columns<char[4]>::count == 1, "one identifier");
    return Columns<int>::count == 1 && Columns<char[3]>::count == 3
        && Columns<const char[4]>::count == 4;
}

int main() { return !run_case(); }
```

**推演结果**

`int[4]` 与 `char[3]` 匹配数组模式，各自得到 4 和 3。精确的 `char[4]` 使用全特化。`const char[4]` 仍匹配数组模式，推导出的 `T` 是 `const char`。

## 二、真实案例 - MSVC STL `<type_traits>`

[type_traits · L144-L157](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/type_traits#L144-L157) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty>
struct _NO_SPECIALIZATIONS_OF_TYPE_TRAITS remove_extent { // remove array extent
    using type = _Ty;
};

template <class _Ty, size_t _Ix>
struct remove_extent<_Ty[_Ix]> {
    using type = _Ty;
};

template <class _Ty>
struct remove_extent<_Ty[]> {
    using type = _Ty;
};
```

`remove_extent` 的主模板保持输入类型。两处偏特化分别匹配已知界和未知界数组，各剥掉最外面的一层。

## 三、注意事项

全特化需要在会导致隐式实例化的首次使用之前声明。函数模板不支持偏特化，要按实参形状改变函数行为时可以考虑重载。

## 进阶实验 · 两个偏特化同时匹配时怎么办

仪表板有两条独立的排版规则。窄屏采用 `Compact` 省去字段名，`Metres<T>` 类型的整数读数需要显示单位。先只写这两条偏特化，思考在窄屏上显示 `8` 米时编译器能否选出唯一规则。

| 实参 | 按样式匹配 | 按单位匹配 | 目标输出 |
| --- | --- | --- | --- |
| `int, Full` | 否 | 否 | `value=8` |
| `int, Compact` | 是 | 否 | `8` |
| `Metres<int>, Full` | 否 | 是 | `length=8 m` |
| `Metres<int>, Compact` | 是 | 是 | `8m` |

最后一行需要比较偏特化的匹配范围。样式规则接受普通整数，单位规则接受完整样式。两者都能匹配对方无法匹配的类型，偏序关系无法选出胜者。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <string>
#include <type_traits>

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

int main() { return !run_case(); }
```

**重现歧义。** 暂时删去最后一个偏特化。找到首次需要 `ShortLabel::show` 的位置，再沿诊断回到那两个相互竞争的定义。交换它们的先后次序无法解除歧义。

补上的 `Label<Metres<T>, Compact>` 限定了两个维度。它接受的实参也都能匹配前两条规则，因此更特化。`T` 仍可变化，`long` 的零值用例能发现只给 `int` 写全特化的遗漏。各特化都要自行提供 `show`，主模板的成员不会自动复制过来。

## 四、练习代码

- 0 - [拆出数组长度，再把四元素 char 数组单独映射到一列。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/02-specialization/0.cpp)
- 1 - [补齐紧凑样式、带单位的读数以及同时满足两条规则的偏特化。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/02-specialization/1.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/02-specialization/0.cpp`

```bash
d2x checker templates-02-specialization-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++14 的[变量模板](../cpp14/04-variable-templates.md)也支持偏特化。下一节会在模板内部引用另一个模板的结果。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
