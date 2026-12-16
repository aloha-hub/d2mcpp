<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./11-call-once.html
[English]: ../en/concurrency/11-call-once.html

# 一次成功与失败重试 - call_once

两个模块都需要读取同一份配置。C++11 的 `call_once` 让它们共享一次成功的初始化，加载失败时保留下次尝试的机会。对读并发书第 3 章。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/call_once) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/11-call-once.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/11-call-once/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

只用一个原子布尔量抢到“开始加载”的资格，其他调用者仍然不知道数据何时完整，也不知道异常后如何重试。这里把成功条件定义为初始化函数正常返回。

## 一、基础用法和场景

把 `once_flag` 和对应的数据放在同一对象。第一次调用同步抛出。第二轮让后台与主线程同时具备读取资格，任何一方都可以完成初始化。所有读路径都经过同一个标志。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <mutex>
#include <future>
#include <stdexcept>

class Settings {
    std::once_flag once;
    int attempts = 0;
    int port = 0;
public:
    int read() {
        std::call_once(once, [this] {
            if (++attempts == 1) throw std::runtime_error("retry");
            port = 8080;
        });
        return port;
    }
    int tries_after_join() const { return attempts; }
};

bool run_case() {
    Settings s;
    try { s.read(); return false; }
    catch (const std::runtime_error&) {}
    auto a = std::async(std::launch::async, [&] { return s.read(); });
    int b = s.read();
    return a.get() == 8080 && b == 8080 && s.tries_after_join() == 2;
}

int main() { return !run_case(); }
```

**推演结果**

同一个标志上的主动执行按序进行，异常结束的调用把异常交给自己的调用者。成功执行与被动调用的返回同步，普通字段 `port` 因此可见。读取尝试次数安排在两个读者都结束之后。

## 二、真实案例 - MSVC STL `<xcall_once.h>`

[xcall_once.h · L101-L105](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xcall_once.h#L101-L105) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    if (_Pending != 0) {
        _Init_once_completer _Op{_Once, _Init_once_init_failed};
        _STD invoke(_STD forward<_Fn>(_Fx), _STD forward<_Args>(_Ax)...);
        _Op._DwFlags = 0;
    }
```

内部守卫先带着失败标记构造。回调正常返回才清零标记。如果回调抛出异常，栈展开时保留失败信息。

## 三、注意事项

失败前写入的副作用不会自动撤销。例中有意保留尝试次数。实际加载可先在局部构造完整结果，成功后再提交。不要从回调递归进入同一个标志。

## 四、练习代码

- 0 - [让同一标志串行执行初始化，验证两次尝试和两个成功读者。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/11-call-once/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/11-call-once/0.cpp`

```bash
d2x checker concurrency-11-call-once-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 的函数局部静态对象也支持线程安全初始化。需要重新加载时考虑[读写快照](../cpp14/10-shared-lock.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
