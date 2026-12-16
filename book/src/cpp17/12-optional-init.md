<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./12-optional-init.html
[English]: ../en/cpp17/12-optional-init.html

# 缺省值与零 - if 初始化和 optional

配置里的重试次数为零时要禁用重试，缺少该项时采用默认次数。C++17 的 `optional` 表示“有或没有”，带初始化语句的 `if` 把查找位置限制在分支内。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/optional) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/12-optional-init.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/12-optional-init/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

用 0 表示查找失败会意外打开重试。用 `operator[]` 查表还可能插入新键。读取接口接受常量引用，让编译器排除这类写入。

## 一、基础用法和场景

分号前的迭代器在条件和两个分支内都可用。返回 `it->second` 会构造带值的结果，即使这个整数为 0。调用方决定缺省策略。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <optional>
#include <map>
#include <string>

std::optional<int> find_limit(const std::map<std::string, int>& m,
                              const std::string& key) {
    if (auto it = m.find(key); it != m.end()) return it->second;
    return std::nullopt;
}

bool run_case() {
    const std::map<std::string, int> limits{{"retry", 0}};
    auto zero = find_limit(limits, "retry");
    auto absent = find_limit(limits, "delay");
    return zero && *zero == 0 && !absent
        && zero.value_or(5) == 0 && absent.value_or(5) == 5;
}

int main() { return !run_case(); }
```

**推演结果**

`if (zero)` 检查有无值，`if (*zero)` 才检查整数真假。后者必须先保证有值。将映射表清空，两个查找都应返回空状态。

## 二、真实案例 - MSVC STL `<optional>`

[optional · L511-L516](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/optional#L511-L516) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        if (this->_Has_value) {
            return static_cast<const _Ty&>(this->_Value);
        }

        return static_cast<remove_cv_t<_Ty>>(_STD forward<_Ty2>(_Right));
    }
```

`value_or` 的两个返回路径分别读取已有值或转换后备值。它按值返回，不能通过返回值修改原对象。

## 三、注意事项

`value_or(load_config())` 会先求值函数实参，即使命中也会读配置。昂贵或有副作用的后备逻辑可写成 `opt ? *opt : load_config()`。空对象的 `value()` 会抛出 `bad_optional_access`。

## 四、练习代码

- 0 - [区分查无此键和显式零值，只有前者采用默认值。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/12-optional-init/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp17/tests/12-optional-init/0.cpp`

```bash
d2x checker cpp17-12-optional-init-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 的 `switch` 也支持初始化语句。要记录不同失败原因，可考虑[多种结果类型](./16-variant.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
