<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./22-parallel-sort.html
[English]: ../en/concurrency/22-parallel-sort.html

# 限制并行度的归并排序 - parallel sort

用 C++11 的 `std::async` 实现原书第 8 章中的任务划分思路。把整数序列拆成互不重叠的两段，分别排序，等待完成后再归并。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/algorithm/inplace_merge) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/22-parallel-sort.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/22-parallel-sort/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

如果每次递归都新建两个线程，几百个元素也可能耗尽线程资源。若只分别排序后直接拼接，结果又可能是 `[1, 5, 2, 4]`。需要同时控制并行度和归并时机。

## 一、基础用法和场景

1. 预算包含当前调用者，0 和 1 都采用串行排序。长度不超过 32 时也直接调用 `std::sort`。
2. 把半开区间分为 `[first, mid)` 和 `[mid, last)`，左边交给异步任务，当前线程负责右边。双方只修改各自的整数元素，不改变容器结构。
3. `left.get()` 等待左侧完成并传播异常。两段都已排序，才满足 `std::inplace_merge` 的前置条件。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <algorithm>
#include <future>
#include <initializer_list>
#include <vector>

using Position = std::vector<int>::iterator;

void parallel_sort(Position first, Position last, unsigned budget) {
    const auto n = last - first;
    if (budget < 2 || n <= 32) {
        std::sort(first, last);
        return;
    }
    const auto mid = first + n / 2;
    const unsigned left_budget = budget / 2;
    auto left = std::async(std::launch::async, [=] {
        parallel_sort(first, mid, left_budget);
    });
    parallel_sort(mid, last, budget - left_budget);
    left.get();
    std::inplace_merge(first, mid, last);
}

bool run_case() {
    for (int n : {0, 1, 32, 33, 257}) {
        std::vector<int> input;
        for (int i = n; i > 0; --i) input.push_back(i % 17 - 8);
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        for (unsigned budget : {0u, 1u, 3u, 4u}) {
            auto values = input;
            parallel_sort(values.begin(), values.end(), budget);
            if (values != expected) return false;
        }
    }
    return true;
}

int main() { return !run_case(); }
```

**推演结果**

257 项、预算 3 时，左边 128 项分到 1，右边 129 项分到 2。右边还能再拆成 64 和 65 项。任何时刻参与排序的执行者至多 3 个。测试用串行排序核对完整数组，同时覆盖空区间、阈值两侧、负数和重复值。

## 二、真实案例 - MSVC STL `<execution>`

[execution · L2980-L2989](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/execution#L2980-L2989) （有删节，宏和内部名称沿用仓库快照）。

```cpp
                const size_t _Mid       = _Base + _Visitor._Shift;
                const size_t _End       = _Mid + _Visitor._Shift;
                const auto _Base_offset = _Team._Get_chunk_offset(_Base);
                const auto _Mid_offset  = _Team._Get_chunk_offset(_Mid);
                const auto _End_offset  = _Team._Get_chunk_offset(_End);
                const auto _Temp_range  = _Temp_buf._Get_temp_buffer_for_chunk_range(_Base, _End);
                _STD _Buffered_inplace_merge_unchecked(_Basis._Get_first(_Base, _Base_offset),
                    _Basis._Get_first(_Mid, _Mid_offset), _Basis._Get_first(_End, _End_offset),
                    _Mid_offset - _Base_offset, _End_offset - _Mid_offset, _Temp_range.first, _Temp_range.second,
                    _Pred);
```

这个并行归并分支也要计算起点、中点和终点，并把已有的临时空间交给内部归并函数。辅助缓冲区可影响开销，`inplace` 仅表示结果写回原区间。

## 三、注意事项

阈值 32 便于教学，实际需要按任务成本测量。合并阶段仍有串行工作，申请额外空间也会影响耗时。底层 `std::sort` 不稳定。异步启动可能失败，异常时不能假设原序列完全未变。

## 四、练习代码

- 0 - [计算中点，分配剩余预算，在异步任务完成后归并相邻的有序区间。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/22-parallel-sort/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/22-parallel-sort/0.cpp`

```bash
d2x checker concurrency-22-parallel-sort-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

从 C++17 起，也可以向标准库排序算法传入[执行策略](./09-parallel-algorithms.md)。策略不承诺实际启动多少线程。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
