<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./03-lambda-init-capture.html
[English]: ../en/cpp14/03-lambda-init-capture.html

# lambda 初始化捕获 - lambda init capture

初始化捕获(也叫广义 lambda 捕获)是 C++14 给 lambda 捕获列表带来的扩展: 可以写 `[name = expr]`, 在捕获的位置用**任意表达式**初始化一个新成员, 而不只是「把外层某个变量抓进来」

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/lambda#Lambda_capture) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp14/03-lambda-init-capture.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/03-lambda-init-capture/0.cpp) |  |

**为什么引入?**

- C++11 的捕获列表只能写变量名, 想捕获「计算后的值」必须先在外面落一个临时变量
- 只能拷贝或引用,**无法移动** —— `std::unique_ptr` 这类只能移动的对象根本进不了 lambda
- 无法给捕获的成员改名, 外层叫 `owner`, lambda 里就必须叫 `owner`

**和普通捕获的区别?**

- `[x]` —— 把外层变量 `x` 按值拷贝成一个同名的成员
- `[y = x + 1]` —— 用表达式 `x + 1` 初始化一个叫 `y` 的成员, 它和外层的 `x` 没有关系
- `[p = std::move(x)]` —— 用移动构造初始化成员, 这是 C++11 捕获做不到的

## 一、基础用法和场景

### 捕获表达式的结果

```cpp
int base = 10;

// C++11: 必须先算出来再捕获
int b = base + 5;
auto f1 = [b](int x) { return x + b; };

// C++14: 直接在捕获列表里算
auto f2 = [b = base + 5](int x) { return x + b; };
```

`f2` 里的 `b` 是 lambda 自己的成员, 之后改外层的 `base` 不会影响它 —— 和按值捕获的行为一致, 但初始化来源可以是任意表达式

### 捕获时移动

这是初始化捕获最不可替代的场景: 只能移动的类型(`unique_ptr`)、或者拷贝代价很高的对象, 唯一的进入 lambda 的途径就是移动

```cpp
auto owner = std::make_unique<Counter>();
owner->value = 7;

auto read_owner = [c = std::move(owner)]() {
    return c->value;          // c 是 unique_ptr<Counter>, 已经移进 lambda
};

read_owner();                 // 7
// owner 现在是 nullptr
```

C++11 里这段代码写不出来: `[owner]` 要求拷贝, 而 `unique_ptr` 的拷贝构造是 deleted

### 给捕获成员改名

使用同名捕获时, lambda 内部的名字被外层变量绑定死了。初始化捕获可以改名, 让 lambda 的代码更贴合自己的语义:

```cpp
std::string msg = "hello";

auto greet = [text = msg + "!"] {
    return text;              // 内部叫 text, 外部叫 msg
};
```

### 可变 lambda 与状态

`mutable` 和初始化捕获常一起出现 —— 后者让 lambda 拥有真正的状态成员, 前者让成员可以被修改:

```cpp
auto counter = [n = 0]() mutable {
    return ++n;
};

counter();   // 1
counter();   // 2
```

每次调用修改的是 lambda 自己保存的 `n`, 不是外层的任何变量。这个模式在需要「带状态的回调」时很实用

## 二、真实案例 - STL 中的初始化捕获

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/xpolymorphic_allocator.h`](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/xpolymorphic_allocator.h));`_STD` 等为库内部宏, 阅读时可忽略

### 把指针搬进 lambda

`polymorphic_allocator` 在实现 `construct` 时, 需要让一个 lambda 持有裸指针并把它交给构造逻辑。这里用的正是初始化捕获:

```cpp
// MSVC STL · stl/inc/xpolymorphic_allocator.h (有删节)
auto _Construct_fn = [this, _Ptr](auto&&... _Construct_args) {
    _STD _Construct_in_place(*_Ptr, _STD forward<decltype(_Construct_args)>(_Construct_args)...);
};
```

`_Ptr` 是函数参数, 通过 `[_Ptr]` 按值捕获进 lambda; `this` 捕获为了访问成员。更关键的是**参数包**`auto&&... _Construct_args` 配合泛型 lambda —— 这两项能力(C++14 的泛型 lambda + 初始化捕获)在这一行里同时出现, 也正好说明它们为什么总是一起演进

> 小结: 初始化捕获让 lambda 从「只能引用外层变量」变成「可以拥有任意初始化的自有成员」。它是把 lambda 当作真正的函数对象来用的前提

## 三、注意事项

### 初始化捕获按值拷贝/移动, 不是引用

`[x = y]` 永远是**拷贝或移动**, 不存在「初始化捕获的引用」。想要引用语义, 得显式自己包一层:

```cpp
int v = 1;

auto by_value = [x = v]() mutable { x = 2; };   // 改的是 lambda 的拷贝
auto by_ref   = [&r = v]() { r = 3; };          // 显式捕获引用
```

第二种 `[&r = v]` 是「给引用起个名字」的惯用写法, 常用于捕获 `this->member` 但不捕获整个 `this`

### 移动捕获后原对象处于已移走状态

```cpp
auto owner = std::make_unique<T>();
auto f = [c = std::move(owner)] { /* ... */ };
// 此后 owner 是 nullptr, 不能再解引用
```

这是移动语义的常规约定, 但在捕获列表里更容易被忽略 —— 因为「捕获」这个词听起来像是只读的

### lambda 不是 const 时才能移动出成员

默认 lambda 的 `operator()` 是 `const` 的, 所以在 lambda 内部无法修改捕获的成员。要修改必须加 `mutable`, 而要**移动出**成员(而不只是修改)则通常需要显式声明 lambda 为 `mutable` 并保证只调用一次

### 与 std::bind 的对比

C++11 时代要把对象搬进回调, 只能退而用 `std::bind` + `std::ref` 那一套。初始化捕获 + 泛型 lambda 基本替代了 `std::bind` 的绝大多数用法, 新代码不应再写 `std::bind`

## 四、练习代码

### 练习代码主题

- 0 - [初始化捕获 — 表达式捕获 / 移动捕获 / 改名捕获](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/03-lambda-init-capture/0.cpp)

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
d2x checker lambda-init-capture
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
