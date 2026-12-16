# 执行策略与并行归约

[English](../en/concurrency/09-parallel-algorithms.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 10 章 · 示例最低标准 C++17，课程练习统一使用 C++23。

原书第 10 章讨论 C++17 并行算法。指定执行策略首先是给算法实现增加许可和限制，而不是保证启动若干线程。

## 执行策略的契约

| 策略 | 版本 | 对回调的重要要求 |
| --- | --- | --- |
| seq | C++17 | 在调用线程中按规定顺序调用；仍是带策略重载 |
| par | C++17 | 允许多线程；共享修改必须同步 |
| par_unseq | C++17 | 允许并行和同线程内不排序执行，不能调用要求向量化安全限制禁止的同步操作 |
| unseq | C++20 | 允许同线程内不排序执行，同样需遵守向量化安全限制 |

标准策略允许实现选择串行执行。`par_unseq`/`unseq` 中不要用互斥锁保护累加器或让回调相互等待，应让回调只操作独立元素或返回局部结果。

通过标准执行策略重载调用的元素操作若抛出未捕获异常，会调用 terminate，**包括 seq**；算法自身分配内存失败则可按标准规则抛出 bad_alloc。不能把普通无策略算法的异常传播规则直接套到带策略重载上。

## reduce 和 accumulate 不同

accumulate 按指定的左折叠顺序计算；reduce 允许重组和重排归约，即使没有传执行策略。运算需要在允许的组合下保持预期结果；浮点加法不是数学意义上的结合运算，减法也不是，因此结果可能与顺序折叠不同。

本例用整数加法，并以 0LL 指定累加类型。只有所有允许的中间求和都在 long long 范围内，才能依赖整数加法的精确结果；“最后结果不溢出”本身并不充分。这个无策略版本验证归约语义，便于在尚未实现执行策略的标准库上练习。

## 标准库支持是单独的检查项

安装支持 C++17 语法的编译器，不保证它配套的标准库提供 execution 重载。可检查 `<execution>` 以及 `__cpp_lib_parallel_algorithm`，再确认算法后端的链接依赖。有些 libstdc++ 配置需要 TBB；旧版 Apple libc++ 未提供这些重载。普通 reduce 检查通过不能作为策略后端可用的证据。

下面额外的可执行探针只在特性宏表明实现提供支持时调用带 seq 策略的 reduce；其他实现验证普通版本。它只验证 seq 重载的可用性，不证明 par 会使用多个线程。项目不因为缺少可选后端阻断其余并发课程。

## 可运行示例

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <numeric>
#include <vector>

long long reduce_values(const std::vector<int>& values) {
    return std::reduce(values.begin(), values.end(), 0LL);
}

bool run_case() {
    const std::vector<int> values{1, -2, 3, 4, 5};
    return reduce_values(values) == 11 && reduce_values({}) == 0 &&
           reduce_values({7}) == 7;
}

int main() { return !run_case(); }
```

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <numeric>
#include <vector>
#if __has_include(<execution>)
#include <execution>
#endif
int main() {
    const std::vector<int> values{1, 2, 3};
#if defined(__cpp_lib_parallel_algorithm) && __cpp_lib_parallel_algorithm >= 201603L
    return std::reduce(std::execution::seq, values.begin(), values.end(), 0) != 6;
#else
    return std::reduce(values.begin(), values.end(), 0) != 6;
#endif
}
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/09-parallel-algorithms/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 09-parallel-algorithms
d2x checker concurrency-09-parallel-algorithms-0
mcpp test -p solutions concurrency/09-parallel-algorithms
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
