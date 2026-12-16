<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./45-dependent-names.html
[English]: ../en/cpp11/45-dependent-names.html

# 依赖名消歧 - typename 与 template

同一段解码代码，参数从具体类改成模板参数后，编译器可能在 `<` 处报错。本节用 C++11 的类型别名解释更早就存在的依赖名规则。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/dependent_name) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/45-dependent-names.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/45-dependent-names/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

编译器读模板定义时还不知道 `F`。`F::value_type * p;` 既像指针声明，又像两个量相乘。先让解析器知道名字属于哪一类，实例化时才有机会检查它是否真的存在。

## 一、基础用法和场景

`typename` 告诉编译器把后面的限定名按类型解析。成员访问后的 `template` 表示接下来是成员模板，尖括号包着模板实参。两个关键字解决不同位置的歧义。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
template<class T>
struct Field {
    using value_type = T;
    T value;
    template<class U> U read() const { return static_cast<U>(value); }
};

template<class F>
long decode(const F& field) {
    typename F::value_type raw = field.value;
    return raw > 0 ? field.template read<long>() : 0L;
}

bool run_case() {
    return decode(Field<int>{-1}) == 0 && decode(Field<short>{9}) == 9;
}

int main() { return !run_case(); }
```

**推演结果**

负数走零值分支，正数调用 `read<long>()`。即使运行时只会走一边，模板实例化仍要求普通条件表达式的两边都合法。把 `read` 改成非模板再编译，能看到消歧与接口检查是两步。

## 二、真实案例 - MSVC STL `<iterator>`

[iterator · L40-L43](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/iterator#L40-L43) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _CONSTEXPR20 back_insert_iterator& operator=(const typename _Container::value_type& _Val) {
        container->push_back(_Val);
        return *this;
    }
```

插入迭代器的赋值运算符需要容器的元素类型。容器是模板参数，`typename` 让形参声明在定义处就可解析。

## 三、注意事项

若从依赖基类继承 `read`，可写 `this->template read<long>()`。`this->` 把查找推迟到实例化。不要用宏替换关键字来掩盖错误。

## 四、练习代码

- 0 - [为局部类型和成员模板调用分别补上消歧关键字。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/45-dependent-names/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp11/tests/45-dependent-names/0.cpp`

```bash
d2x checker cpp11-45-dependent-names-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++20 放宽了部分只可能出现类型的上下文。练习保留 C++11 形式。继续读[检测惯用法](../cpp17/14-detection.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
