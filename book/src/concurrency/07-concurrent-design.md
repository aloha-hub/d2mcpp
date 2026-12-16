# 任务划分、局部归约与性能

[English](../en/concurrency/07-concurrent-design.html)

> 独立模块：[并发编程实战](./00-overview.md) · 原书第 8 章 · 示例最低标准 C++11，课程练习统一使用 C++23。

原书第 8 章讨论任务/数据分解、缓存、负载均衡和异常安全。先减少共享写入，通常比给共享计数器换一种原子序更值得尝试。

## 用范围表达所有权

把输入分成互不重叠的半开区间，每个任务仅返回局部和，最后由调用方串行合并。values 在任务完成前保持有效且不被修改；函数只读引用并不能阻止调用方另一个线程偷偷修改它，这是接口的调用前提。

区间端点用商余划分，覆盖不能整除的尾部；空输入提前返回，避免除以零。requested 为零时退到一个任务，线程数量不超过元素数量和教学上限 8。商余划分也避免了直接用 `n * i / workers` 在极大 n 时引入的乘法溢出。long long 降低小整数求和的溢出风险，但不保证任意输入都不会溢出。

## async 是任务工具，不是可移植线程池

显式 async 使任务异步执行，future 负责结果和异常传递。局部 futures 比输入引用先销毁；若启动后续任务或 get 抛异常，现有 async 状态的最终释放会等待工作结束，借用的输入仍有效。任务没有相互依赖，不存在等待同一受限池中未调度子任务的问题。

每块创建一个异步任务只是教学实现。小输入应评估直接顺序求和；实际重复请求可复用下一章的线程池。比较性能要使用相同数据、优化级别和足够工作量，分别记录吞吐、尾延迟和线程/队列规模。不要把“启动了多个线程”当成更快的证明。

频繁更新同一缓存行会导致竞争和伪共享；局部归约可减少这种写入。padding 和对齐的收益依赖布局和平台，应通过测量判断，不能把某个固定缓存行大小当作所有平台的事实。

## 可运行示例

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <cstddef>
#include <vector>
#include <future>
#include <numeric>
#include <algorithm>
#include <thread>

long long parallel_sum(const std::vector<int>& values, unsigned requested) {
    if (values.empty()) return 0;
    const std::size_t workers = std::min<std::size_t>(
        values.size(), std::min(8u, std::max(1u, requested)));
    std::vector<std::future<long long>> partials;
    partials.reserve(workers);
    for (std::size_t i = 0; i < workers; ++i) {
        const auto block = values.size() / workers;
        const auto extra = values.size() % workers;
        const auto begin = i * block + std::min(i, extra);
        const auto end = begin + block + (i < extra ? 1 : 0);
        partials.push_back(std::async(std::launch::async, [&, begin, end] {
            return std::accumulate(values.begin() + begin, values.begin() + end, 0LL);
        }));
    }
    long long total = 0;
    for (auto& partial : partials) total += partial.get();
    return total;
}

bool run_case() {
    std::vector<int> values(1003);
    std::iota(values.begin(), values.end(), -501);
    const auto expected = std::accumulate(values.begin(), values.end(), 0LL);
    return parallel_sum(values, 3) == expected && parallel_sum(values, 0) == expected &&
           parallel_sum({}, 4) == 0 && parallel_sum({7}, 100) == 7 &&
           parallel_sum({1, 2, 3, 4, 5}, 2) == 15;
}

int main() { return !run_case(); }
```

## 动手练习

补全[练习 0](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/07-concurrent-design/0.cpp)中的 `D2X_YOUR_ANSWER`，通过检查后删除 `d2x::wait()`。

```bash
mcpp test -p src/concurrency 07-concurrent-design
d2x checker concurrency-07-concurrent-design-0
mcpp test -p solutions concurrency/07-concurrent-design
```

[环境准备](../base/chapter_1.md) · [模块路线](./00-overview.md)
