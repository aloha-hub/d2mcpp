<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./15-apply-invoke.html
[English]: ../en/cpp17/15-apply-invoke.html

# 统一调用 - apply 与 invoke

任务队列里，一个任务由可调用对象和一组参数组成。C++17 的 `apply` 展开元组，`invoke` 统一函数、成员函数指针与成员数据指针的调用规则。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/apply) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/15-apply-invoke.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/15-apply-invoke/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

`f(args...)` 不能直接套在成员指针上。`invoke(&Total::add, t, 5)` 对应 `t.add(5)`。`apply` 则负责把元组拆成这里的对象和实参。

## 一、基础用法和场景

`make_tuple` 默认保存退化后的值，遇到 `std::ref(t)` 会解包成引用。先让成员函数修改目标，再通过成员数据指针取回同一字段的左值，检查地址。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <functional>
#include <tuple>
#include <utility>

struct Total {
    int sum = 0;
    int add(int x) { return sum += x; }
};

bool run_case() {
    Total t;
    auto args = std::make_tuple(std::ref(t), 5);
    int result = std::apply(&Total::add, args);
    auto& field = std::invoke(&Total::sum, t);
    ++field;
    return result == 5 && t.sum == 6 && &field == &t.sum;
}

int main() { return !run_case(); }
```

**推演结果**

第一次调用返回 5。`auto&` 让第二步操作直接修改原字段，最终为 6。若省掉 `ref`，加法会落在副本上，返回值仍为 5，只有最后的状态检查能揭露错误。

## 二、真实案例 - MSVC STL `<tuple>`

[tuple · L1237-L1240](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/tuple#L1237-L1240) （有删节，宏和内部名称沿用仓库快照）。

```cpp
constexpr decltype(auto) _Apply_impl(_Callable&& _Obj, _Tuple&& _Tpl, index_sequence<_Indices...>)
    noexcept(noexcept(_STD invoke(_STD forward<_Callable>(_Obj), _STD get<_Indices>(_STD forward<_Tuple>(_Tpl))...))) {
    return _STD invoke(_STD forward<_Callable>(_Obj), _STD get<_Indices>(_STD forward<_Tuple>(_Tpl))...);
}
```

逐层读返回语句。`get` 取列，`...` 重复取列，`forward` 保留元组值类别，`invoke` 接收展开结果。它对应 [C++14 下标序列](../cpp14/09-index-sequence.md) 中的手写投影。

## 三、注意事项

把任务交给后台时，引用不会延长对象寿命。元组中含独占指针且目标按值接收时通常要传 `std::move(args)`。约定此类任务只能消费一次。

## 四、练习代码

- 0 - [保留原对象身份，分别展开参数并取得成员引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/15-apply-invoke/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp17/tests/15-apply-invoke/0.cpp`

```bash
d2x checker cpp17-15-apply-invoke-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 可用 `std::is_invocable` 检查调用形式。与[线程池](../concurrency/08-thread-pool.md)结合时还要明确任务所有权。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
