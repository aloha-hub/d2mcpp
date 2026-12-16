<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./38-thread-raii.html
[English]: ../en/cpp11/38-thread-raii.html

# 让 std::thread 在所有路径上可汇合

> 系统学习并发请进入[并发编程实战](../concurrency/00-overview.md)，按线程、同步、内存模型、容器和线程池的顺序练习。

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`std::thread` 的析构函数是标准库里最「暴力」的一个: 如果对象仍是 **joinable** 状态, 它会直接调用 `std::terminate`. 这意味着一行忘记的 `join()`, 就能让整个程序无声地死掉

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/thread/~thread) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/38-thread-raii.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/38-thread-raii/0.cpp) |  |

**joinable 与 unjoinable**

| 状态 | 何时出现 |
| --- | --- |
| **joinable** | 刚创建且绑定到线程; 或已运行结束但尚未 join/detach |
| **unjoinable** | 默认构造(空句柄); 已 move 出去; 已 join; 已 detach |

注意「已运行结束」仍然是 joinable —— 必须显式 `join()` 或 `detach()` 才能解除

## 一、为什么析构必须 terminate

假设 `std::thread` 析构时有两种「温和」选择:

| 方案 | 后果 |
| --- | --- |
| 隐式 join | 析构突然阻塞, 可能出现难以调试的性能问题(甚至死锁) |
| 隐式 detach | 线程继续访问已销毁的对象 → 未定义行为, 更难调试 |

两者都比「直接终止」更糟(因为更难定位)。所以标准选择了 `terminate`: **强制你在所有路径上都明确表态**

## 二、异常路径是最容易漏的

```cpp
void doWork() {
    std::thread t([]{ /* ... */ });

    if (some_condition) {
        return;          // 提前返回: t 没有被 join → terminate
    }

    t.join();
}
```

问题在于: 只要有**任何**一条路径提前离开函数(early return、`break`、异常), `t.join()` 就被跳过。

异常路径尤其危险 —— 它通常不在正常测试覆盖范围内:

```cpp
void doWork() {
    std::thread t([]{ /* 耗时任务 */ });
    setup();             // 这里抛异常
    t.join();            // 永远不会执行 → terminate
}
```

## 三、解法: RAII 包装

C++11/14/17 可按策略编写包装器；C++20 已提供自动请求停止并 join 的 std::jthread。下面演示旧标准下的 join/detach 策略:

<!-- cpp-check: std=c++11 headers=thread,utility,type_traits,stdexcept mode=run -->
```cpp
class ThreadRAII {
public:
    enum class DtorAction { join, detach };

    ThreadRAII(std::thread&& t, DtorAction a)
        : action_(a), t_(std::move(t)) {}

    ~ThreadRAII() {
        if (t_.joinable()) {                  // 判断必不可少
            if (action_ == DtorAction::join) {
                t_.join();
            } else {
                t_.detach();
            }
        }
    }

    ThreadRAII(const ThreadRAII&) = delete;
    ThreadRAII& operator=(const ThreadRAII&) = delete;

    ThreadRAII(ThreadRAII&&) = default;
    ThreadRAII& operator=(ThreadRAII&&) = delete; // 避免向仍 joinable 的目标默认赋值

    std::thread& get() { return t_; }

private:
    DtorAction action_;
    std::thread t_;                           // 在 action_ 初始化之后构造，成员逆序销毁
};
```
<!-- cpp-check-after:
static_assert(std::is_move_constructible<ThreadRAII>::value, "move construction");
static_assert(!std::is_move_assignable<ThreadRAII>::value, "no unsafe default assignment");
int main() {
    bool finished = false;
    try {
        ThreadRAII guard(std::thread([&] { finished = true; }), ThreadRAII::DtorAction::join);
        throw std::runtime_error("interrupt");
    } catch (const std::runtime_error&) {}
    return !finished; // join 与线程完成建立同步
}
-->

在不自我 join、线程能正常结束且借用对象生命周期满足要求时，可让异常路径也完成等待:

```cpp
{
    ThreadRAII guard(std::thread([]{ /* ... */ }), ThreadRAII::DtorAction::join);
    setup();                  // 即使这里抛异常, guard 的析构也会 join
}
```

### 三个设计细节

1. **析构里必须先判 `joinable()`** —— 如果线程已经 join 过, 再 join 会抛异常
2. **禁用拷贝** —— `std::thread` 本身不可拷贝, 包装类也不应可拷贝
3. **禁用默认移动赋值** —— std::thread 的目标仍 joinable 时，默认移动赋值会 terminate。这里保留移动构造，删除移动赋值；若要支持赋值，需先按策略处理已有线程。析构函数体先执行，再逆序销毁成员；不要把成员顺序当成裸 thread 会自动 join 的保证。

### 为什么没有直接继承 std::thread

继承会引入一堆问题: `std::thread` 的析构不是虚函数(继承后通过基类指针删除会 UB); 而且 `ThreadRAII` 需要改变析构语义, 继承反而让调用方可能绕过包装。**组合优于继承**在这里是硬性要求

## 四、真实案例 - STL 中的 thread 与 joinable

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/thread`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/thread));`_THROW` 等为库内部宏, 阅读时可忽略

### joinable 的实现: 看原生句柄是否为空

```cpp
// MSVC STL · stl/inc/thread (有删节)
_NODISCARD bool joinable() const noexcept {
    return _Thr._Id != 0;
}
```

判断标准非常简单: 原生线程句柄是否有效。这也解释了为什么「线程已运行结束」仍然是 joinable —— 句柄还没被清理

### detach 与 join 的职责

`join()` 做两件事: 等待线程结束 + 释放句柄; `detach()` 只做第二件。两者都会让 `joinable()` 变成 false, 因为它们都在清理句柄。这就是为什么 RAII 包装里必须先判断 `joinable()`

### 新标准提供了什么

C++20 的 std::jthread 选择了析构时请求停止并 join 的策略，适合许多拥有线程的作用域。自定义 join/detach 策略仍可有用途，但不能宣称标准库始终不提供自动等待的类型。

> 小结: `std::thread` 的析构 terminate 不是「设计缺陷」, 而是逼你在所有路径上明确表态(join 还是 detach). RAII 包装让这个表态自动覆盖异常路径, 是工程上的标准解法

## 五、注意事项

### 优先用 std::jthread(C++20)

C++20 的 `std::jthread` 在析构时自动 `join`, 且支持 `stop_token` 协作式取消。新代码应优先用它, 本章的 RAII 类主要用于 C++11/14/17 项目

```cpp
{
    std::jthread t([]{ /* ... */ });
}   // 析构请求停止并 join；仍需避免自我 join、死锁等错误
```

### detach 不是一个好选择

`detach()` 让线程脱离管理, 于是:

- 无法知道它何时结束
- 程序退出时它可能仍在运行(访问已销毁的静态对象 → UB)
- 通常意味着设计上出了问题

使用 detach 需要明确的独立所有权和退出协议，不能仅凭“守护线程”这个名字认定生命周期安全。

### 别在析构里 join 而线程在等这个对象

```cpp
~Worker() {
    t_.join();       // 线程内部若在等 this->something, 可能死锁
}
```

析构中 join 等于「等待线程结束」, 如果线程依赖正在析构的对象, 就永远不会结束

### 局部 thread 的建议写法

```cpp
std::thread t(work);
// ... 中间逻辑可能抛异常 ...
t.join();
```

这种写法在中间抛异常时就是 terminate。改成立即包进 RAII:

```cpp
ThreadRAII guard(std::thread(work), ThreadRAII::DtorAction::join);
// ... 安全 ...
```

### 管理线程的成员与共享状态的顺序

```cpp
class Worker {             // C++20 示意
    std::string name_;     // 先构造，后销毁
    std::jthread thread_;  // 后构造，先请求停止并等待
};
```

让管理线程的成员晚于所借用状态声明，可使它先等待再销毁状态。裸 std::thread 不会自动等待；采用裸线程时，需在析构函数体等位置明确完成停止/join，且避免依赖已销毁状态或持有线程需要的锁。

## 六、练习代码

### 练习代码主题

- 0 - [ThreadRAII — joinable 判断 / move 语义 / 异常路径自动 join](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/38-thread-raii/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker thread-raii
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`std::thread` 为 C++11
> **后续优化**:
> - **C++20**:`std::jthread` 析构自动 join, 并支持 `stop_token` 协作取消
> - **C++20**:`std::stop_source` / `std::stop_callback` 完善取消机制
>
> **教学提示**:本课练习以 c++23 编译, 但 `ThreadRAII` 是 C++11 时代的通用解法; 新代码建议直接用 `std::jthread`

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
