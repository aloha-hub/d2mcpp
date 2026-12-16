<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./24-thread-sanitizer.html
[English]: ../en/concurrency/24-thread-sanitizer.html

# ThreadSanitizer 实验 - 检查并发记账

两名工作者各登记 1000 笔，每笔 3 元。C++11 的互斥量保护整个记账操作。本节同时使用动态检测和业务断言，比较它们分别能发现哪些错误。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/lock_guard) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/24-thread-sanitizer.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/24-thread-sanitizer/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

假设记录数和累计金额由两个独立的锁保护。每次访问都有同步，读者仍可能拿到第 50 笔的记录数和第 51 笔的总额。ThreadSanitizer（TSan）跟踪运行中缺少同步的冲突访问。它不知道一笔等于 3 元，这个条件必须由程序自己检查。

## 一、基础用法和场景

先圈出共享内存，再逐条列出谁读、谁写和使用的锁。两处写入构成一次提交。读取者在同一把锁下复制整对数值，离开锁后才做断言。两个 future 都在局部账本销毁前完成。启动第二个任务若抛出异常，第一个异步句柄先析构并等待任务结束。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <future>
#include <utility>
#include <type_traits>

class Ledger {
    mutable std::mutex gate;
    int count = 0;
    int total = 0;
public:
    void add(int amount) {
        std::lock_guard<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock every update");
        ++count;
        total += amount;
    }
    std::pair<int, int> snapshot() const {
        std::lock_guard<std::mutex> guard(gate);
        static_assert(std::is_same<decltype(guard),
                      std::lock_guard<std::mutex>>::value, "lock the whole snapshot");
        return {count, total};
    }
};

bool run_case() {
    Ledger ledger;
    auto write = [&] {
        for (int i = 0; i < 1000; ++i) ledger.add(3);
    };
    auto first = std::async(std::launch::async, write);
    auto second = std::async(std::launch::async, write);
    bool coherent = true;
    for (int i = 0; i < 200; ++i) {
        auto s = ledger.snapshot();
        if (s.second != 3 * s.first) coherent = false;
    }
    first.get();
    second.get();
    return coherent && ledger.snapshot() == std::make_pair(2000, 6000);
}

int main() { return !run_case(); }
```

**推演结果**

中间读数可以全是零，也可以已经完成。任何时刻都应满足 `total == 3 * count`。取回两个任务的结果后，再检查精确总数，防止把“每次都返回空快照”当成正确实现。数值范围限于本实验。

### 在项目根目录运行

检查器提取并发和项目章节中明确允许执行的代码块，使用 `-g -O1 -fno-omit-frame-pointer -fsanitize=thread` 编译。先探测运行库，再用示例标准和 C++23 各执行一次。报告内搜索 `24-thread-sanitizer`，查看 `passed`、`standard` 和错误输出。诊断里的 `example.cpp` 是生成的临时文件，行号从代码块第一行头文件开始计。

```bash
CXX=clang++ python3 scripts/ci/doc-examples.py --tsan --jobs 2 --report target/tsan.json
```

**对照实验**　复制代码到独立文件，只把 `total += amount` 改成 `total += amount + 1`，保留两把作用域锁。重新编译运行后，检查会返回 1，两个写者最终累计 8000 元。这个改动没有引入数据竞争，TSan 可以不报告。恢复原式后再运行。若探测报运行库缺失，请安装与编译器匹配的 TSan 运行库。

## 二、真实案例 - MSVC STL `<mutex>`

[mutex · L433-L442](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/mutex#L433-L442) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    explicit lock_guard(_Mutex& _Mtx) : _MyMutex(_Mtx) { // construct and lock
        _MyMutex.lock();
    }

    lock_guard(_Mutex& _Mtx, adopt_lock_t) noexcept // strengthened
        : _MyMutex(_Mtx) {} // construct but don't lock

    ~lock_guard() noexcept {
        _MyMutex.unlock();
    }
```

构造时取得互斥量，析构时释放。核查调用栈时从读写字段的那一行向外看，确认两条路径持有的是同一个互斥量实例。

## 三、注意事项

调试时先看两次冲突操作的线程、地址和源码行，再看线程创建位置和预期的同步关系。修复后使用相同编译开关复测。一次无报告不能覆盖未执行的路径，也无法判定业务语义。配合[确定性丢失更新](./10-testing-debugging.md)比较两种检查。

## 四、练习代码

- 0 - [在写入和快照路径分别使用作用域锁，确认中间不变量与最终总数。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/24-thread-sanitizer/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/24-thread-sanitizer/0.cpp`

```bash
d2x checker concurrency-24-thread-sanitizer-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 已支持这个同步协议。TSan 属于工具链能力。继续给[异步日志](../projects/05-async-logger.md)检查日志条数和关闭边界。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
