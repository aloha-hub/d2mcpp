<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./32-default-capture.html
[English]: ../en/cpp11/32-default-capture.html

# 避免使用默认捕获模式 - avoid default capture

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`[=]` 和 `[&]` 省事, 但它们把「闭包依赖什么」这件事藏了起来。`[&]` 直接带来悬垂引用风险; `[=`]` 看起来安全, 却在你捕获指针(包括 `this`)时给出虚假的安全感

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda#Lambda_capture) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/32-default-capture.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/32-default-capture/0.cpp) |  |

**三个概念先分清**

| 术语 | 是什么 | 何时存在 |
| --- | --- | --- |
| lambda 表达式 | 源码里的那段代码 | 编译期 |
| 闭包类(closure class) | 编译器为 lambda 生成的类 | 编译期 |
| 闭包(closure) | 闭包类的对象 | 运行期 |

捕获列表定义的是**闭包类的数据成员**。所以「捕获了指针」意味着「闭包类里有一个指针成员」—— 指针指向的东西是否还活着, 与此无关

## 一、按引用捕获的风险

### 悬垂引用的经典场景

```cpp
using Filters = std::vector<std::function<bool(int)>>;
Filters filters;

void add_divisor_bad() {
    int divisor = 5;
    filters.emplace_back([&](int value) { return value % divisor == 0; });
}   // divisor 在这里销毁, 但闭包还在 filters 里
```

函数返回后 `divisor` 已经消失, 闭包里的引用成了悬垂引用。**调用这个 filter 就是未定义行为**。

危险之处在于: 编译完全通过, 测试可能也通过(如果没调用那个 filter), 问题在运行时才爆发

### 显式捕获至少让风险可见

```cpp
filters.emplace_back([&divisor](int value) { return value % divisor == 0; });
```

行为完全一样(一样悬垂), 但代码里写明了 `divisor`, 读者会自然地问「`divisor` 能活多久?」

### 「马上用完所以安全」是不可靠的

```cpp
std::all_of(begin(c), end(c), [&](int v) { return v % divisor == 0; });
```

这里确实安全: 闭包只在 `all_of` 内部使用, 不会存活到 `divisor` 之后。

但这份安全**依赖上下文**。一旦这段 lambda 被复制到别处(比如放进 `filters`), 它就变成了悬垂。显式捕获让这种依赖变得显式, 从而更容易在修改时发现问题

## 二、按值捕获的假安全感

### [=] 捕获指针时只拷贝指针

```cpp
void add_divisor_ptr_trap() {
    int* divisor = new int(5);
    filters.emplace_back([=](int v) { return v % *divisor == 0; });
    delete divisor;    // 闭包里的指针立刻悬空
}
```

`[=]` 拷贝的是**指针值**, 不是它指向的内容。所以「按值捕获 = 安全」这个推论是错的。

同样的问题出现在智能指针被 `reset` 时:

```cpp
auto p = std::make_shared<Widget>();
auto f = [=] { return p->value(); };
p.reset();      // 闭包里的 shared_ptr 副本仍持有对象 → 这个例子其实安全
```

注意区分: `shared_ptr` 的**副本会延长对象生命周期**(因为是所有权语义), 而裸指针不会。这也是优先用智能指针的一个理由

### [=] 在成员函数里捕获 this

```cpp
class Widget {
    int value_ = 0;
public:
    auto reader() {
        return [=] { return value_; };    // 实际捕获的是 this 指针
    }
};
```

`[=]` 在成员函数中会**隐式捕获 `this`**。于是:

- 闭包内访问 `value_` 等价于 `this->value_`
- 如果对象比闭包先销毁, 闭包持有悬垂的 `this`

而且从代码上**完全看不出它捕获了 `this`** —— 这是 `[=]` 最危险的地方。

推荐写法:

```cpp
return [this] { return value_; };        // 至少写明了
// 或 C++17
return [*this] { return value_; };       // 拷贝整个对象
```

C++17 的 `[*this]` 按值捕获对象本身, 是「只想拿一份当前状态」时最安全的写法

### C++20 弃用通过 [=] 隐式捕获 this

C++20 起通过 [=] 隐式捕获 this 被弃用，通常仍能编译，编译器可能给出警告；不是该功能已被删除。这是一个明确的改进 —— 但也意味着旧代码需要调整

## 三、推荐做法

### 写显式捕获

| 意图 | 写法 |
| --- | --- |
| 只要这个 int 的值 | `[divisor]` |
| 要修改这个变量 | `[&divisor]` |
| 只需此对象的当前内容 | `[*this]`(C++17) |
| 需要对象本身(可能要调成员函数) | `[this]` |
| 需要移动进闭包 | `[p = std::move(ptr)]`(C++14) |

显式按值捕获可以使返回后的闭包独立持有这个整数：

<!-- cpp-check: std=c++14 mode=run -->
```cpp
auto make_filter(int divisor) {
    return [divisor](int value) { return value % divisor == 0; };
}
int main() {
    auto filter = make_filter(5); // 返回后仍持有 divisor 的值
    return !filter(10) || filter(11);
}
```

### 需要移动或表达式初始化时, 只能用初始化捕获

`[=]` / `[&]` 无法表达:

- 把 `unique_ptr` 移进闭包
- 用表达式的结果初始化成员
- 给捕获的成员改名

这些都需要 C++14 的初始化捕获, 见 [lambda 初始化捕获](../cpp14/03-lambda-init-capture.md)

### 显式捕获的一个副作用

`[=]` 会捕获「函数体里**实际用到**的变量」, 而显式捕获只列你写的那些。这意味着改成显式捕获后, 可能会发现漏掉了某个依赖 —— 而这**正是收效**: 依赖关系被强制写清楚了

## 四、真实案例 - STL 中的捕获使用

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/ostream`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/ostream) 与 [`stl/inc/future`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/future));`_STD` 等为库内部宏, 阅读时可忽略

### 短暂使用的闭包用 [&] 是合理的

```cpp
// MSVC STL · stl/inc/ostream (有删节)
const auto _Fallback = [&] { return _STD _Print_newline_only_nonunicode(_Ostr); };
```

这里用了 `[&]`, 但它是**安全的**: 闭包是局部变量, 在同一个函数内被立即传给 `_Do_on_maybe_unicode_console`, 生命周期完全被 `_Ostr` 覆盖。

这正是「闭包只在当前作用域内用一次」这种情形的合理用法 —— 也是不以「一律禁止 `[&]`」的方式考虑问题的一个提醒: 关键是**闭包的生命周期是否被被捕获对象覆盖**, 而不是捕获模式本身

### 需要长期存活的闭包会显式捕获

```cpp
// MSVC STL · stl/inc/future (有删节)
const auto _New_state_ptr = [&_MyState]() -> _Associated_state<_P_arg_type_t<_Ret>>* {
```

这里虽然也用了引用捕获, 但**显式写出**了 `&_MyState`, 让读者立刻知道「这个闭包依赖 `_MyState` 的生命周期」。这是两种模式的实际分工: 短期闭包可以偷懒, 长期闭包必须显式

> 小结: 默认捕获不是「错」, 而是**把决定权交给上下文**. 当闭包的生命周期明显被覆盖时, `[&]` 完全合理; 一旦闭包可能活得更久, 就必须写显式捕获, 并确认被捕获对象的生命周期

## 五、注意事项

### 悬垂引用不一定立刻崩溃

`[&]` 导致的问题常常是「读取了已释放的内存」, 可能返回垃圾值、可能崩溃、也可能碰巧正确。**测试通不过不代表没有 bug**

### [=] 不是深拷贝

这一点最容易误解: `[=]` 对指针、`shared_ptr` 里的**指针值**做拷贝, 不复制指向物。想要「快照」, 应该捕获值本身或 `[*this]`

### this 捕获与多线程

`[this]` 的闭包在另一个线程里执行时, 对象可能已经销毁。这类问题比单线程悬垂更难排查 —— 需要保证对象生命周期覆盖所有持有闭包的线程

### 全局变量不用捕获

```cpp
int g = 0;
auto f = [] { return g; };    // ok: 全局变量不需要捕获
```

只有**自动存储期**的局部变量才需要捕获。静态变量和全局变量直接访问

### C++20 之后 [=] 语义有变

通过 [=] 隐式捕获 this 被弃用，推荐 `[=] { return value_; }` 需要改成 `[=, this]` 或 `[this]`。迁移老代码时会遇到

## 六、练习代码

### 练习代码主题

- 0 - [默认捕获 — [&] 的悬垂 / [=] 捕获指针的陷阱 / 显式捕获](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/32-default-capture/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker default-capture
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:lambda 与捕获为 C++11
> **后续优化**:
> - **C++14**:初始化捕获 `[x = expr]`, 可移动、可改名, 见 [初始化捕获](../cpp14/03-lambda-init-capture.md)
> - **C++17**:`[*this]` 按值捕获整个对象
> - **C++20**:通过 [=] 隐式捕获 this 被弃用，推荐显式写 this 或 *this
>
> **教学提示**:本课练习以 c++23 编译; C++20 起的 `[=]` 语义变化在练习中已避开

## 七、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
