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

## 进阶实验 · 移动任务参数，保留接收者身份

线程池通常先保存参数，稍后才调用任务。这里先用同步实验拆开所有权。收件箱由外层持有，任务只借用它。数据载荷由任务独占，调用时按值交给成员函数。

| 元组元素 | 保存形式 | 对右值元组调用 get 的结果 |
| --- | --- | --- |
| 接收者 | `Inbox&` | 引用折叠后仍为 `Inbox&` |
| 载荷 | `unique_ptr<int>` | 得到右值引用，可用于构造成员函数的按值参数 |

`std::ref` 经过 `make_tuple` 解包为引用。传递右值元组时，apply 将各个元素按对应的值类别交给 invoke。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <tuple>
#include <functional>
#include <memory>
#include <utility>
#include <type_traits>

struct Inbox {
    int sum = 0;
    int accept(std::unique_ptr<int> payload) {
        if (!payload) return -1;
        sum += *payload;
        return sum;
    }
};

bool run_case() {
    Inbox box;
    auto args = std::make_tuple(std::ref(box), std::make_unique<int>(8));
    using Bundle = decltype(args);
    static_assert(std::is_same_v<std::tuple_element_t<0, Bundle>, Inbox&>);
    static_assert(!std::is_copy_constructible_v<Bundle>);
    auto deliver = &Inbox::accept;
    int first = std::apply(deliver, std::move(args));
    if (first != 8 || box.sum != 8 || std::get<1>(args)) return false;
    return std::apply(deliver, std::move(args)) == -1 && box.sum == 8;
}

int main() { return !run_case(); }
```

**第二次调用会发生什么**　`move(args)` 本身只做转换。第一次调用用独占指针初始化形参，源指针随后为空。第二次调用进入显式的空指针分支，返回 -1，累计值仍为 8。这个断言依赖 `unique_ptr` 的移动契约和本例对空载荷的处理，不能推广到任意可移动对象。

如果去掉 `ref`，按值存储的接收者也能完成加法，但原对象不会改变。真正异步提交时还需要保证接收者活到任务结束。对照[通用线程池](../projects/03-thread-pool.md)的任务存储方式。

## 四、练习代码

- 0 - [保留原对象身份，分别展开参数并取得成员引用。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/15-apply-invoke/0.cpp)
- 1 - [让调用修改原始收件箱并且只消费一次独占资源。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/15-apply-invoke/1.cpp)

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
