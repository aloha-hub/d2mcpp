<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./16-generalized-unions.md
[English]: ../en/cpp11/16-generalized-unions.html

# 广义联合体

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。
在C++11之后引入了`generalized (non-trivial) unions`，广义非平凡联合体。

联合体的数据成员共享内存。
联合体的大小至少容纳最大的数据成员。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference-union](https://cppreference.com/w/cpp/language/union.html) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/16-generalized-unions.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/16-generalized-unions/0.cpp) |  |

**为什么引入**

- 可以直接放入诸如`std::string`的对象，不需要使用指针。
- 更好的管理数据成员的生命周期。

**现在的联合与之前有什么区别**

- 最多只有一个变体成员可以具有默认成员初始化器
- 联合体可以包含具有非平凡特殊成员函数的非静态数据成员。

```c++
union S {
  int a;
  float b;
  std::string str; // C++11 之前是不能直接放入这种数据成员的，或者使用静态成员
  S() {}
  ~S() {}
}
```

## 一、基础的用法和场景

联合体的 sizeof 是固定的，至少容纳最大成员并满足对齐要求；不会随当前活跃成员或 vector 长度变化。动态分配的资源不算进 vector/string 对象自身的 sizeof。

### 切换非平凡成员必须管理生命周期

下面是 C++11 教学实现，外层标记记录当前活跃成员。先构造待用 vector，再销毁字符串并原位构造 vector；不能在尚未构造的 vector 上直接调用赋值。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <new>
#include <string>
#include <utility>
#include <vector>

class Value {
    union Storage {
        std::string text;
        std::vector<int> numbers;
        Storage() : text("123456") {}
        ~Storage() {} // 外层根据标记调用正确成员的析构
    } storage_;
    bool has_numbers_ = false;
public:
    Value() = default;
    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;
    void set_numbers(std::vector<int> values) {
        if (has_numbers_) {
            storage_.numbers = std::move(values);
        } else {
            storage_.text.~basic_string();
            ::new (static_cast<void*>(&storage_.numbers)) std::vector<int>(std::move(values));
            has_numbers_ = true;
        }
    }
    ~Value() {
        if (has_numbers_) storage_.numbers.~vector();
        else storage_.text.~basic_string();
    }
};
```
<!-- cpp-check-after:
int main() { Value value; value.set_numbers({1, 2}); value.set_numbers({3}); }
-->

联合体不会自动替你调用旧活跃非平凡成员的析构，空的 union 析构也不会释放字符串或 vector 资源。这里的拷贝被禁用；若要支持拷贝/移动，还需按活跃标记分别实现。一般业务代码可优先用 C++17 的 std::variant 来封装这些职责。

### 匿名联合体

```cpp
struct Number {
    enum class Kind { integer, real } kind;
    union { int integer; double real; };
};
```

匿名联合体的成员进入外层作用域，但仍须遵守活跃成员和生命周期规则。

## 二、真实案例 - STL 中的广义联合体

**std::variant 的内部存储 - 递归广义联合体**
> 以仓库内置的 [MSVC STL](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl) 中的 `std::variant` 实现为例 (源码: [`msvc-stl/stl/inc/variant`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/variant#L343-L399)), `_CONSTEXPR20` / `_STD` 是库内部宏, 阅读时可忽略

```cpp
// MSVC STL · msvc-stl/stl/inc/variant (有删节)
template <class _First, class... _Rest>
class _Variant_storage_<false, _First, _Rest...> {
public:
    union {
        remove_cv_t<_First> _Head;
        _Variant_storage<_Rest...> _Tail;
    };

    _CONSTEXPR20 ~_Variant_storage_() {
        // 联合体不知道哪个成员活跃, 析构由外层 variant 控制
    }
    // ...
};
```

`std::variant` 通过递归联合体在一块内存里容纳多个不同类型, 非平凡析构版本必须显式定义析构函数 — 这正是 C++11 广义联合体的核心能力: 联合体可以包含有非平凡特殊成员函数的成员, 但需要手动管理生命周期

**std::any 的小对象优化 - 联合体做类型擦除存储**
> `std::any` 使用联合体将小对象、大对象指针和原始缓冲区合并到同一块内存 (源码: [`msvc-stl/stl/inc/any`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/any#L362-L376))

```cpp
// MSVC STL · msvc-stl/stl/inc/any (有删节)
class any {
    struct _Storage_t {
        union {
            unsigned char _TrivialData[_Any_trivial_space_size];
            _Small_storage_t _SmallStorage;
            _Big_storage_t _BigStorage;
        };
        uintptr_t _TypeData;
    };

    union {
        _Storage_t _Storage{};
        max_align_t _Dummy;
    };
};
```

> 小结: `std::variant`、`std::any` 的核心存储都依赖广义联合体。C++11 之前联合体只能容纳 POD 类型, 标准库不得不用原始字节缓冲区 + placement new 的迂回方案; 广义联合体让代码可以直接表达"多选一"的内存布局, 并由外层封装负责跟踪活跃成员与管理生命周期, 因而更易维护

## 三、注意事项

**可访问性**

`union`和`struct`一样，默认的数据成员都是`public`。

**联合体的析构**
> 有非平凡成员时，通常由外层标签记录活跃成员，并显式析构它；union 析构函数本身不会自动选择成员。

```cpp
union M {
  char* str1;
  char* str2;
  ~M() {
    delete str1; // 如果有效数据是str2的话就会错误
  }
};
```

**匿名联合体的限制**
> 匿名联合体是无法包含成员函数和静态数据成员。

```cpp
union {
  int a;
  static int b; // 错误：不能有静态数据成员
  int print() {...}; // 错误：不能有成员函数
};
```

**未定义行为**
> 如果访问无效的数据成员，会发生不可预知的行为。

```cpp
union M {
  int a;
  double b;
};

M m;
m.a = 1;
double c = m.b; // 错误：未定义行为
```

## 四、练习代码

### 练习代码主题

- 0 - [联合体默认成员初始化 - 最多一个变体成员可带默认初始化器](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/16-generalized-unions/0.cpp)
- 1 - [联合体包含非平凡类型及生命周期管理 - placement new 构造 / 显式析构](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/16-generalized-unions/1.cpp)
- 2 - [带标签的鉴别联合体 - 用 enum + union 实现简易 variant](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/16-generalized-unions/2.cpp)

### 练习代码自动检测命令

```
d2x checker generalized-unions
```

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)