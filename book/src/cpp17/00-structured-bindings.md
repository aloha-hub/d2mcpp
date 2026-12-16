<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./00-structured-bindings.html
[English]: ../en/cpp17/00-structured-bindings.html

# 结构化绑定 - structured bindings

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

结构化绑定是 C++17 引入的语法 `auto [a, b, ...] = expr;`, 用一个声明把表达式拆成若干个有名字的部分. 它解决的是「访问复合类型的数据总要写 `.first` / `.second` / `it->first` / `std::get<1>(t)`」这种纯粹的样板代码问题

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/structured_binding) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/00-structured-bindings.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/00-structured-bindings/0.cpp) |  |

**为什么引入?**

- 访问 `pair` / `tuple` / 聚合结构体的多个成员, 在 C++17 之前只能逐个解构: 先声明变量, 再逐个赋值, 或者写一串 `.first` / `.second`
- 遍历 `std::map` 时 `it->first` / `it->second` 满屏, 语义被语法噪音淹没
- 返回多个值的函数, 调用方需要一层临时对象 + 逐字段搬运

**和逐个赋值的区别?**

- 结构化绑定**只写一次类型**, 名字个数由右侧对象决定, 不需要重复写 `int a = p.first;` 这类冗余
- 绑定名**不是独立的变量**, 而是右侧对象的各部分的别名 —— 这一点直接决定 `auto` 与 `auto&` 的差别
- 绑定的名字个数在编译期必须与对象的部分个数完全一致, 多一个少一个都是编译错误

## 一、基础用法和场景

### 基本语法

被绑定的对象有三种形态: `pair` / `tuple` 这类 **tuple-like** 类型、**满足成员分解规则的类**、以及**数组**. 三者的绑定规则一致: **有几个部分, 就写几个名字**

<!-- cpp-check: std=c++17 reject=c++14 headers=utility,string,tuple,type_traits scope=main mode=run -->
```cpp
std::pair<int, std::string> user { 42, "momo" };
auto [id, name] = user;      // id: int, name: std::string

std::tuple<int, double, char> rec { 7, 2.5, 'x' };
auto [n, ratio, tag] = rec;  // 三个元素 → 三个名字

int arr[3] { 10, 20, 30 };
auto [a0, a1, a2] = arr;     // 数组长度 3 → 三个名字
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(id), int>::value, "pair binding type");
return id != 42 || name != "momo" || n != 7 || a0 != 10 || a1 != 20 || a2 != 30;
-->

聚合结构体按**成员的声明顺序**一一对应:

```cpp
struct Point { int x; int y; };

Point p { 3, 4 };
auto [px, py] = p;   // px = 3, py = 4
```

### 名字个数必须精确匹配

这是最容易踩的一条: 名字个数与部分个数不一致, 编译器直接报错, 而不是「剩下的默认取 0」或「多余的忽略掉」

```cpp
struct Point { int x; int y; };
Point p { 3, 4 };

auto [px] = p;          // error: 只有 1 个名字, 但 Point 有 2 个成员
auto [a, b, c] = p;     // error: 3 个名字, 但只有 2 个成员
auto [px, py] = p;      // ok
```

### 引用绑定: auto 与 auto& 的区别

`auto [a, b] = expr;` 创建隐藏对象；左值源通常拷贝，xvalue 源可移动，prvalue 可直接构造隐藏对象, 绑定名指向的是那份拷贝, 改它不影响原对象. 想通过绑定名修改原对象, 必须用引用

```cpp
std::pair<int, int> coord { 1, 2 };

auto [x, y] = coord;      // 拷贝
x = 100;                  // coord.first 仍然是 1

auto& [rx, ry] = coord;   // 引用
rx = 10;                  // coord.first 变成 10
```

同理, 只想读、不想拷贝时用 `const auto&`, 可以省掉一次拷贝:

```cpp
const auto& [cx, cy] = coord;   // 只读视图, 没有拷贝
```

### 遍历容器: 告别 it->first

这是结构化绑定最日常的用途. 遍历 `std::map` 时一次拿到 key 和 value:

```cpp
std::map<std::string, int> scores {
    { "alice", 90 },
    { "bob", 80 },
};

// C++17 之前
for (auto it = scores.begin(); it != scores.end(); ++it) {
    std::cout << it->first << ": " << it->second << "\n";
}

// C++17
for (const auto& [who, score] : scores) {
    std::cout << who << ": " << score << "\n";
}
```

需要在遍历时修改元素, 就把 `const auto&` 换成 `auto&`:

```cpp
for (auto& [key, value] : scores) {
    value += 5;   // 直接修改 map 里的值
}
```

元素本身是结构体时, 也能直接绑定到它的字段名:

```cpp
struct Item { std::string name; int price; };
std::vector<Item> items { { "pen", 3 }, { "book", 20 } };

for (const auto& [item_name, price] : items) {
    std::cout << item_name << " cost " << price << "\n";
}
```

## 二、真实案例 - STL 中的结构化绑定

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/ranges`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/ranges));`_RANGES` 等为库内部宏, 阅读时可忽略

### 一次拿到子区间的首尾

`ranges` 内部在实现子区间搜索时, 需要同时拿到匹配区间的起点和终点. 返回值是一个包含两个迭代器的结构, 用结构化绑定一次取出:

```cpp
// MSVC STL · stl/inc/ranges (有删节)
auto [_Begin, _End] = _RANGES search(subrange{_Current, _Last}, _Parent->_Pattern);
```

如果不使用结构化绑定, 这里要么先落一个临时对象再逐个 `.first` / `.second`, 要么拆成两行分别调用 —— 前者啰嗦, 后者会重复搜索. 标准库自己也在用「一次声明、多个名字」这种写法, 说明它解决的问题在真实代码里足够高频

> 小结: 结构化绑定把「复合类型 → 多个名字」这一步从「先拿对象、再逐个取字段」压成一条声明. 它改变的不是表达能力, 而是访问复合数据时语法噪音的密度 —— 这正是它能被广泛接受的原因

## 三、注意事项

### 绑定名对应隐藏对象或引用对象的各部分

`auto [x, y] = coord;` 的 x/y 对应隐藏对象的部分，通常不修改原 coord；`auto& [x, y] = coord;` 则可修改原对象。绑定名有各自的类型规则，不是同一个“隐藏匿名类型”。普通成员可以通过绑定名取地址，地址有效期取决于实际对象；位域则不能取地址。与其他局部名字一样，同一作用域不能重复声明 x/y。

### 结构化绑定不能省略任何一个名字

C++17 没有「跳过某个位置」的语法. 想要第 2 个元素, 也必须给第 1 个起个名字(通常用不到就 `(void)` 掉):

```cpp
std::tuple<int, double, char> rec { 7, 2.5, 'x' };

auto [n, ratio, tag] = rec;   // 三个都得写
(void)n; (void)tag;           // 用不到的名字显式抑制未使用告警
```

C++17 没有省略绑定位置的语法。C++26 的无名变量/结构化绑定包属于后续扩展，不能把单个 `_` 当成可变长度的通用跳过符。

### 位域和引用成员可以分解

<!-- cpp-check: std=c++17 headers=type_traits scope=main mode=run -->
```cpp
struct S { unsigned bits : 3; int& ref; };
int n = 1;
S s{1, n};
auto& [bits, ref] = s;
bits = 3; // 修改位域；仍不能取 &bits
ref = 4;  // 修改 n
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(ref), int&>::value, "reference member");
return bits != 3 || n != 4;
-->

有用户提供构造函数的非聚合类，也可能满足成员分解要求；应检查成员可访问性、成员分布以及 tuple-like 协议等具体规则。

### 结构化绑定与移动语义

`auto [a, b] = std::move(obj);` 绑定的是 `obj` 移动后的结果, 原对象处于已移走状态. 只有在确实要「把内容搬走」时才这样写, 常规遍历一律用 `const auto&`

## 四、练习代码

### 练习代码主题

- 0 - [结构化绑定基础 — pair / 聚合结构体 / tuple / 数组](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/00-structured-bindings/0.cpp)
- 1 - [引用绑定与遍历 — auto& / map 遍历 / 结构体元素](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/00-structured-bindings/1.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker structured-bindings
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 五、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
