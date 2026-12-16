<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./23-parallel-find.html
[English]: ../en/concurrency/23-parallel-find.html

# 并行查找最早匹配 - parallel find

原书第 8 章讨论并行查找。用 C++11 的 future 和原子下标保留 `std::find` 的顺序语义，即使数据中有重复项也返回最左匹配。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/algorithm/find) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/23-parallel-find.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/23-parallel-find/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

后半段可能先发现 7。此时若设置全局停止标志，前半段尚未处理的 7 就会丢失。已知命中位置只足以排除它右边的搜索。

## 一、基础用法和场景

把输入按连续区间分给各工作线程，最后一块接收余数。`best` 从长度 `n` 开始，代表尚未命中。每一块从左向右扫描，只要当前位置小于已知上界就仍可能改进结果。命中时用 CAS 实现原子最小值，失败后用更新过的 `limit` 再判断。

调用线程搜索第一个区间，其他区间的边界按值捕获。最后等待全部 future，确保左侧尚未完成的工作有机会修正结果。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <future>
#include <initializer_list>
#include <vector>

void search_block(const std::vector<int>& values, int target,
                  std::size_t begin, std::size_t end,
                  std::atomic<std::size_t>& best) {
    for (auto i = begin; i < end; ++i) {
        auto limit = best.load(std::memory_order_relaxed);
        if (i >= limit) break;
        if (values[i] != target) continue;
        while (i < limit && !best.compare_exchange_weak(
                limit, i, std::memory_order_relaxed)) {}
        break;
    }
}

std::size_t parallel_find(const std::vector<int>& values, int target,
                          std::size_t workers) {
    const auto n = values.size();
    if (!n) return 0;
    workers = std::min(n, std::max<std::size_t>(1, workers));
    const auto width = n / workers;
    std::atomic<std::size_t> best{n};
    std::vector<std::future<void>> tasks;
    for (std::size_t k = 1; k < workers; ++k) {
        const auto first = k * width;
        const auto last = k + 1 == workers ? n : first + width;
        tasks.push_back(std::async(std::launch::async, [&, first, last] {
            search_block(values, target, first, last, best);
        }));
    }
    search_block(values, target, 0, width, best);
    for (auto& task : tasks) task.get();
    return best.load(std::memory_order_relaxed);
}

bool run_case() {
    const std::vector<int> values{5, 7, 3, 2, 7, 4, 7, 9};
    std::atomic<std::size_t> best{values.size()};
    search_block(values, 7, 4, 8, best);
    if (best.load() != 4) return false;
    search_block(values, 7, 0, 4, best);
    if (best.load() != 1 || parallel_find({}, 7, 3) != 0) return false;
    for (int key : {5, 7, 9, -1}) {
        const auto pos = std::find(values.begin(), values.end(), key);
        const auto index = static_cast<std::size_t>(pos - values.begin());
        for (auto workers : {0u, 1u, 3u, 10u})
            if (parallel_find(values, key, workers) != index) return false;
    }
    return true;
}

int main() { return !run_case(); }
```

**推演结果**

先单独运行后半段，把上界从 8 降到 4。再运行前半段把它改为 1。这个固定的逆序测试能抓住“谁先报告就选谁”的错误。并行测试再使用串行 `std::find` 作为基准，覆盖首项、重复项、末项、未命中以及线程数超过元素数的情形。

## 二、真实案例 - MSVC STL `<execution>`

[execution · L408-L412](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L408-L412) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    void _Imbue(size_t, const _Ty _Local_result) { // atomically sets the result to min(result, _Local_result)
        _Ty _Expected{_Last};
        while (!_Result.compare_exchange_weak(_Expected, _Local_result) && _Expected > _Local_result) { // keep trying
        }
    }
```

这个标准库收集器也只接受更小的候选值。CAS 失败会刷新 `_Expected`。即使另一线程先报告了位置，当前线程仍可提交更靠左的位置。内部类型名可以忽略。

## 三、注意事项

共享的是单调减小的结果下标，输入只读。relaxed 读到较大的旧上界只会多做工作，返回前还有 future 同步。若还要发布额外的普通数据就必须重新推导同步关系。调用者需要给出合理的线程预算，输入长度本身可能很大。

## 四、练习代码

- 0 - [补全剪枝条件和原子最小值更新，保证重复项选择最小下标。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/23-parallel-find/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/23-parallel-find/0.cpp`

```bash
d2x checker concurrency-23-parallel-find-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++17 可直接使用带[执行策略](./09-parallel-algorithms.md)的 `std::find`。对照[并行排序](./22-parallel-sort.md)思考哪些结果需要等所有任务完成后才能决定。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
