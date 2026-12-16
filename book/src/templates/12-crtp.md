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

## 四、练习代码

- 0 - [让 Word 传入自身类型，在基类中恢复常量派生引用并检查下标上界。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/12-crtp/0.cpp)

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
