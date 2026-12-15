<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./38-thread-raii.html
[English]: ../en/cpp11/38-thread-raii.html

# 让 std::thread 在所有路径上可汇合

`std::thread` 的析构函数是标准库里最「暴力」的一个: 如果对象仍是 **joinable** 状态, 它会直接调用 `std::terminate`. 这意味着一行忘记的 `join()`, 就能让整个程序无声地死掉

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/thread/thread/~thread) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/38-thread-raii.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/src/cpp11/tests/38-thread-raii/0.cpp) |  |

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

标准库没有提供这样的类, 需要自己写一个:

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
    ThreadRAII& operator=(ThreadRAII&&) = default;

    std::thread& get() { return t_; }

private:
    DtorAction action_;
    std::thread t_;                           // 必须最后声明
};
```

用起来就安全了:

```cpp
{
    ThreadRAII guard(std::thread([]{ /* ... */ }), ThreadRAII::DtorAction::join);
    setup();                  // 即使这里抛异常, guard 的析构也会 join
}
```

### 三个设计细节

1. **析构里必须先判 `joinable()`** —— 如果线程已经 join 过, 再 join 会抛异常
2. **禁用拷贝** —— `std::thread` 本身不可拷贝, 包装类也不应可拷贝
3. **`std::thread` 成员必须最后声明** —— 析构顺序与声明顺序相反, 最后声明的成员**最先销毁**。这样 `t_` 会在其他成员之后销毁, 保证析构时其他成员仍然有效

### 为什么没有直接继承 std::thread

继承会引入一堆问题: `std::thread` 的析构不是虚函数(继承后通过基类指针删除会 UB); 而且 `ThreadRAII` 需要改变析构语义, 继承反而让调用方可能绕过包装。**组合优于继承**在这里是硬性要求

## 四、真实案例 - STL 中的 thread 与 joinable

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/thread`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/thread));`_THROW` 等为库内部宏, 阅读时可忽略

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

### 为什么标准不提供 ThreadRAII

标准库对「析构时该 join 还是 detach」无法给出通用答案 —— 这取决于具体用途。提供默认实现反而会掩盖这个决策, 所以留给使用者自己写(或自己定义策略)

> 小结: `std::thread` 的析构 terminate 不是「设计缺陷」, 而是逼你在所有路径上明确表态(join 还是 detach). RAII 包装让这个表态自动覆盖异常路径, 是工程上的标准解法

## 五、注意事项

### 优先用 std::jthread(C++20)

C++20 的 `std::jthread` 在析构时自动 `join`, 且支持 `stop_token` 协作式取消。新代码应优先用它, 本章的 RAII 类主要用于 C++11/14/17 项目

```cpp
{
    std::jthread t([]{ /* ... */ });
}   // 自动 join, 不会 terminate
```

### detach 不是一个好选择

`detach()` 让线程脱离管理, 于是:

- 无法知道它何时结束
- 程序退出时它可能仍在运行(访问已销毁的静态对象 → UB)
- 通常意味着设计上出了问题

**只有一种合理场景**: 守护线程。即便如此也要非常小心生命周期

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

### 成员函数的顺序陷阱

```cpp
class Foo {
    std::thread t_;        // 错误: 先声明
    std::string name_;
};
```

若 `t_` 先声明, 它最后销毁 —— 此时 `name_` 已经销毁, 而线程可能还在用 `name_`。所以 `std::thread` 成员应**最后声明**

## 六、练习代码

### 练习代码主题

- 0 - [ThreadRAII — joinable 判断 / move 语义 / 异常路径自动 join](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/38-thread-raii/0.cpp)

### 练习代码自动检测命令

<details>
<summary>还没有 d2x?点击展开获取方式</summary>

```bash
# 1. 安装 xlings(Linux / macOS)
curl -fsSL https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.sh | bash
# Windows PowerShell:
# irm https://raw.githubusercontent.com/openxlings/xlings/main/tools/other/quick_install.ps1 | iex

# 2. 安装 d2x 并拉取本教程
xlings install d2x -y
d2x install d2mcpp

# 3. 进入项目目录 & 运行检查命令
cd d2mcpp
```

</details>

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
