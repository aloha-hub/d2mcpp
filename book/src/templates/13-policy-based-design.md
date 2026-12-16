<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./13-policy-based-design.html
[English]: ../en/templates/13-policy-based-design.html

# 把选择规则交给策略 - Policy-based design

持续接收整数，只保留最符合业务规则的一项。基于策略的设计把变化的比较规则作为模板参数。C++98 的标准容器适配器已经提供类似接口。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/priority_queue) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/13-policy-based-design.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/13-policy-based-design/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

“如何更新”和“哪个更合适”可以分开测试。算法保存当前值，策略对象只回答候选值能否取代它。对象还可以保存运行时配置。

## 一、基础用法和场景

约定 `prefer(a, b)` 为真表示优先选择 `a`。默认的 `less` 保留最小值，换成 `greater` 就保留最大值。自定义策略通过成员保存除数。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <functional>
#include <initializer_list>

template<class Prefer = std::less<int>>
struct Best {
    int value;
    Prefer prefer;
    explicit Best(int seed, Prefer p = Prefer{}) : value(seed), prefer(p) {}
    void offer(int candidate) {
        if (prefer(candidate, value)) value = candidate;
    }
};

struct ByRemainder {
    int divisor;
    bool operator()(int a, int b) const {
        return a % divisor < b % divisor;
    }
};

bool run_case() {
    Best<> low(8);
    Best<std::greater<int>> high(8);
    Best<ByRemainder> custom(8, ByRemainder{5});
    for (int x : {2, 11, 6}) {
        low.offer(x);
        high.offer(x);
        custom.offer(x);
    }
    return low.value == 2 && high.value == 11 && custom.value == 11;
}

int main() { return !run_case(); }
```

**推演结果**

模 5 时，初值 8 的余数为 3，随后依次为 2、1、1。最后一个 6 与 11 并列，严格比较保留先到的 11。试把除数改为 3，观察获选值如何变化。

## 二、真实案例 - MSVC STL `<queue>`

[queue · L239-L247](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/queue#L239-L247) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty, class _Container = vector<_Ty>, class _Pr = less<typename _Container::value_type>>
class priority_queue {
public:
    using value_type      = typename _Container::value_type;
    using reference       = typename _Container::reference;
    using const_reference = typename _Container::const_reference;
    using size_type       = typename _Container::size_type;
    using container_type  = _Container;
    using value_compare   = _Pr;
```

`priority_queue` 也把容器与比较器作为模板参数，并公开 `value_compare`。它的默认堆顶是最大值，使用前要核对比较器与输出位置的关系。

## 三、注意事项

示例的取余策略约定正除数和非负输入。用于排序的策略还应满足严格弱序，不能把小于随手改成小于等于。

## 四、练习代码

- 0 - [选取默认和反向比较器，按候选值在前的顺序调用保存的策略。](https://github.com/mcpp-community/d2mcpp/blob/main/src/templates/tests/13-policy-based-design/0.cpp)

[准备环境](../base/chapter_1.md) · `src/templates/tests/13-policy-based-design/0.cpp`

```bash
d2x checker templates-13-policy-based-design-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++14 的[泛型 lambda](../cpp14/00-generic-lambdas.md)也能充当策略。具名策略通常更适合需要公开配置字段的接口。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
