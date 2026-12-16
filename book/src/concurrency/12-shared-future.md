<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./12-shared-future.html
[English]: ../en/concurrency/12-shared-future.html

# 一次发布，多个读者 - shared_future

主线程和工作线程都要读取同一个计算结果。C++11 的 `shared_future` 允许复制句柄并重复取值。对读并发书第 4 章和《Effective Modern C++》条款 39。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/shared_future) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/12-shared-future.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/12-shared-future/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

条件变量需要另存状态并约定谓词。这里结果只发布一次，尚未开始等待的读者稍后也应读到它。共享状态还能保存异常。

## 一、基础用法和场景

`get_future()` 对同一个 promise 只取一次。`share()` 把唯一句柄转换为共享句柄，原句柄失效。让闭包按值捕获一份副本，工作线程只接触自己的句柄。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <future>
#include <stdexcept>

bool run_case() {
    std::promise<int> source;
    auto once = source.get_future();
    auto shared = once.share();
    auto read = [shared] { return shared.get() + 1; };
    auto worker = std::async(std::launch::async, read);
    source.set_value(20);
    int first = shared.get();
    int second = shared.get();
    return !once.valid() && shared.valid() && first == 20
        && second == 20 && worker.get() == 21;
}

int main() { return !run_case(); }
```

**推演结果**

主线程读两次 20，工作线程加一得到 21。若改用 `set_exception`，每次 `get` 都会重新抛出保存的异常。`wait` 只等待就绪，不取值也不传播该异常。

## 二、真实案例 - MSVC STL `<future>`

[future · L934-L937](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/future#L934-L937) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    const _Ty& get() const {
        // block until ready then return the stored result or throw the stored exception
        return this->_Get_value();
    }
```

普通对象版本的 `get` 返回 `const T&`。这里接到局部整数中完成复制。若把引用带出最后一个共享状态持有者的寿命，就可能悬垂。

## 三、注意事项

先安排生产者再等待。若把设置结果放在 `worker.get()` 后面，两边会互等。共享状态也无法自动保护结果指向的可变数据。

## 四、练习代码

- 0 - [转换唯一句柄并兑现结果，检查原句柄失效以及重复读取。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/12-shared-future/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/12-shared-future/0.cpp`

```bash
d2x checker concurrency-12-shared-future-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 已能表达一次性广播。需要重复发送不同数据时使用[队列](./05-lock-based-queue.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
