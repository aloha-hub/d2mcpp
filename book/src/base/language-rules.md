# 规则与版本速查

[模板路线与两书页码对照](./reading-map.md)

课程练习统一使用 C++23。章节所属目录表示主要讲解的标准，不代表其中所有标准库设施、教学对照和 STL 实现片段都能在那个旧标准下编译。代码旁的版本标注优先；模板化简写、实现宏与缺陷修正也要分别检查。

推荐先阅读[模板基础](../cpp11/19-template-basics.md)和[模板类型推导](../cpp11/24-template-type-deduction.md)，再学习[右值引用](../cpp11/04-rvalue-references.md)、[移动](../cpp11/05-move-semantics.md)、[完美转发](../cpp11/20-perfect-forwarding.md)与 [SFINAE](../cpp11/21-sfinae.md)。已有章节地址保留，便于按练习编号查找。

| 能力 | 最低标准或版本边界 |
| --- | --- |
| auto、decltype、explicit operator bool、固定底层类型枚举 | C++11 |
| decltype(auto)、泛型 lambda、init-capture、变量模板、二进制字面量/数字分隔符 | C++14 |
| constexpr 中的局部变量和循环、聚合支持 NSDMI | C++14 |
| enable_if_t、make_unique、非成员 cbegin/cend | C++14 |
| 类型萃取 _v、标准 void_t、constexpr lambda、折叠、inline 变量、CTAD | C++17 |
| 聚合允许公有非虚基类 | C++17 |
| index_sequence、shared_timed_mutex、shared_lock | C++14 |
| if 初始化语句、同类型纯右值直接构造、optional、variant、string_view、apply、invoke | C++17 |
| 自动聚合 CTAD、bind_front、constexpr bind、jthread | C++20 |
| user-declared 构造使类失去聚合资格；[=] 隐式捕获 this 被弃用 | C++20 |
| bind_back、隐式移动对 return (local) 的值类别影响 | C++23 |
| auto x{1} 推导为 int | N3922 缺陷修正，现代实现通常追溯适用于旧模式 |

## 类型、值类别和生命周期

| 写法 | 声明类型/推导结果 | 生命周期含义 |
| --- | --- | --- |
| int&& r = 1 | r 的类型是 int&&；表达式 r 通常是 lvalue | 这里直接绑定临时量可延长生命周期 |
| decltype(name) | 未加括号的名字取声明类型 | 取类型本身不改变对象生命周期 |
| decltype((expr)) | 按表达式值类别推导引用或值 | 保留引用不等于延长被引用对象生命周期 |
| auto [x,y] = source | 创建隐藏对象并分解 | lvalue 源通常拷贝；绑定名对应隐藏对象的部分 |
| auto& [x,y] = source | 引用原对象后分解 | 被借用对象须活得足够久 |

以下示例分别标明标准和预期。应失败的代码用于理解编译器诊断，不应与成功版本拼接成一个程序；悬垂引用示例只检查类型，不访问已经销毁的对象。

<!-- cpp-check: std=c++14 expect=pass -->
```cpp
#include <type_traits>
decltype(auto) value() { int x = 0; return x; }
decltype(auto) reference() { int x = 0; return (x); } // 不要调用后访问结果
static_assert(std::is_same<decltype(value()), int>::value, "by value");
#if __cplusplus > 202002L
static_assert(std::is_same<decltype(reference()), int&&>::value, "C++23 implicit move");
#else
static_assert(std::is_same<decltype(reference()), int&>::value, "C++14 reference");
#endif
```

<!-- cpp-check: std=c++14 expect=pass -->
```cpp
#include <type_traits>
decltype(auto) a{1};
auto b{1};
static_assert(std::is_same<decltype(a), int>::value, "direct list");
static_assert(std::is_same<decltype(b), int>::value, "N3922");
```

<!-- cpp-check: std=c++14 expect=fail -->
```cpp
decltype(auto) a = {1}; // braced-init-list 不适用于这里的 decltype 推导
```

## 常量求值与模板判断

constexpr 声明一种能力；constexpr 初始化、static_assert 等语境提出常量表达式要求。仅传入字面量参数，不会让普通调用自动变成强制常量求值。无捕获 lambda 的常量调用不要求闭包变量一定声明 constexpr；mutable 也不直接排除合法的常量求值。

<!-- cpp-check: std=c++17 expect=pass -->
```cpp
auto f = [](int x) { return x * 2; };
static_assert(f(3) == 6);
constexpr int n = [i = 1]() mutable { return ++i; }();
static_assert(n == 2);
```

traits 必须与实际操作对应。能拷贝赋值，不等于能拷贝构造；能从右值构造，也不证明存在移动构造函数。

<!-- cpp-check: std=c++17 expect=pass -->
```cpp
#include <type_traits>
struct X {
    X() = default;
    X(const X&) = delete;
    X& operator=(const X&) = default;
};
static_assert(std::is_copy_assignable_v<X>);
static_assert(!std::is_copy_constructible_v<X>);
template<class... Ts> struct IntegralOnly {
    static_assert((std::is_integral_v<Ts> && ...));
};
IntegralOnly<int, char> ok;
```

虚函数的返回类型仍需明确，C++20/23 没有允许函数体推导的 virtual auto。

<!-- cpp-check: std=c++20 expect=fail -->
```cpp
struct X { virtual auto f() { return 1; } };
```

## 对象性质、所有权与并发

移动后是否为空由具体类型契约决定，不能靠“源对象被掏空”识别实际调用的构造函数。演示拷贝/移动应使用日志或计数器。接收所有权可以按值传 unique_ptr；借用与接管要用不同接口表达。

<!-- cpp-check: std=c++11 expect=pass -->
```cpp
#include <memory>
#include <type_traits>
struct Owner {
    std::unique_ptr<int> value;
    Owner() = default;
    Owner(const Owner&) = delete;
    Owner& operator=(const Owner&) = delete;
    Owner(Owner&&) = default;
    Owner& operator=(Owner&&) = default;
};
static_assert(!std::is_copy_constructible<Owner>::value, "exclusive");
static_assert(std::is_move_constructible<Owner>::value, "movable");
```

mutex 与 atomic<int> 本身均不可拷贝、不可移动；把它们放进类后，隐式特殊成员也受到限制。语言 const 不提供同步，但标准库另有并发契约；多个变量也不意味着只能使用 mutex，应根据互斥或发布协议选择工具。

<!-- cpp-check: std=c++17 expect=pass -->
```cpp
#include <atomic>
#include <mutex>
#include <type_traits>
static_assert(!std::is_move_constructible_v<std::mutex>);
static_assert(!std::is_move_constructible_v<std::atomic<int>>);
```

vector 的移动赋值 noexcept 条件涉及 allocator，不能直接继承元素的移动赋值异常规格。下面的元素会抛，默认 allocator 的 vector 仍能不抛地转移存储：

<!-- cpp-check: std=c++17 expect=pass -->
```cpp
#include <vector>
#include <utility>
struct Element {
    Element() noexcept(false) {}
    Element(Element&&) noexcept(false) {}
    Element& operator=(Element&&) noexcept(false) { return *this; }
};
static_assert(noexcept(std::declval<std::vector<Element>&>() =
                       std::declval<std::vector<Element>&&>()));
```

聚合、字面值类型、可平凡复制与标准布局是不同性质。成员初始化不是局部变量初始化；字节复制的保证也不能只凭 standard_layout 判断。

<!-- cpp-check: std=c++11 expect=pass -->
```cpp
#include <type_traits>
struct Point { int x, y; };
constexpr Point p{1, 2};
static_assert(p.x + p.y == 3, "literal aggregate");
struct LayoutOnly { int n; ~LayoutOnly() {} };
static_assert(std::is_standard_layout<LayoutOnly>::value, "layout");
static_assert(!std::is_trivially_copyable<LayoutOnly>::value, "copying is separate");
```

## 头文件与版本变化

命名空间级 static inline 仍具有内部链接，每个翻译单元各有一份；外部链接的 inline 变量才有跨翻译单元同一实体的保证。普通命名空间级 constexpr 变量也能取地址，通常各翻译单元独立；类内静态 constexpr 成员从 C++17 起隐含 inline。

同一个类的聚合资格也会随标准改变：

<!-- cpp-check: std=c++17 expect=pass expect23=fail -->
```cpp
struct S { int x; S() = default; };
S s{1};
```

<!-- cpp-check: std=c++20 expect=fail -->
```cpp
struct S { int x; S() = default; };
S s{1}; // C++20：存在 user-declared 构造，不再是聚合
```

STL 源码引用是具体实现的证据，不是该章节最低标准的完整程序。引用链接固定到仓库内置源码的版本；省略内容与教学改写应明确区分。需要执行的示例使用头文件形式，以便同时检查旧标准，不依赖课程的 C++23 import std 环境。
