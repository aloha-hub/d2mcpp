<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./09-perfect-forwarding.html
[English]: ../en/templates/09-perfect-forwarding.html

# 构造工厂与完美转发 - Perfect forwarding

工厂要把一组实参交给目标构造函数，其中可能同时有借用的对象和独占资源。C++11 的转发引用配合参数包可以逐项保留左右值属性，示例用 C++14 的 `make_unique` 创建资源。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/forward) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/09-perfect-forwarding.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/09-perfect-forwarding/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

把所有形参都按值复制会丢失原对象的身份。无条件移动又会让需要绑定左值引用的构造函数不可用。两种需求可以在同一次调用里出现。

## 一、基础用法和场景

每个 `Args` 都独立推导。函数内部的具名形参表达式是左值，展开 `std::forward<Args>(args)...` 时逐项恢复调用者传入的左右值属性。

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <utility>
#include <memory>
#include <string>

struct Job {
    std::string name;
    std::unique_ptr<int> payload;
    Job(const std::string& n, std::unique_ptr<int> p)
        : name(n), payload(std::move(p)) {}
};

template<class Product, class... Args>
Product build(Args&&... args) {
    return Product(std::forward<Args>(args)...);
}

bool run_case() {
    std::string label = "batch";
    auto p = std::make_unique<int>(7);
    auto job = build<Job>(label, std::move(p));
    if (!job.payload) return false;
    auto link = build<std::pair<int&, int>>(*job.payload, 3);
    link.first += link.second;
    return label == "batch" && job.name == label && !p
        && *job.payload == 10 && &link.first == job.payload.get();
}

int main() { return !run_case(); }
```

**推演结果**

第一次构造复制名称并转移独占指针，原指针变空。第二次把 `*job.payload` 作为左值绑定到 `pair` 的引用成员。加 3 之后原资源变为 10，地址检查排除意外副本。

## 二、真实案例 - MSVC STL `<memory>`

[memory · L3670-L3673](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L3670-L3673) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty, class... _Types, enable_if_t<!is_array_v<_Ty>, int> = 0>
_NODISCARD_SMART_PTR_ALLOC _CONSTEXPR23 unique_ptr<_Ty> make_unique(_Types&&... _Args) { // make a unique_ptr
    return unique_ptr<_Ty>(new _Ty(_STD forward<_Types>(_Args)...));
}
```

`make_unique` 把同一组转发后的参数交给 `new _Ty(...)`。它还负责用智能指针接管新对象的所有权。

## 三、注意事项

先检查资源再解引用。引用成员的存活期依赖 `job` 持有的对象。转发不会延长被引用对象的寿命，也不保证能安全地重复消费同一个右值。

## 四、练习代码

- 0 - [接受转发引用包，并在构造目标对象时逐项恢复值类别。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/09-perfect-forwarding/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/09-perfect-forwarding/0.cpp`

```bash
d2x checker templates-09-perfect-forwarding-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

先复习[单参数转发](../cpp11/20-perfect-forwarding.md)，再看 [C++14 的 make_unique](../cpp14/08-make-unique.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
