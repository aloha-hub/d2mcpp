<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./03-lambda-init-capture.html
[English]: ../en/cpp14/03-lambda-init-capture.html

# lambda 初始化捕获 - lambda init capture

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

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

<!-- cpp-check: std=c++14 reject=c++11 scope=main mode=run -->
```cpp
int base = 10;

// C++11: 必须先算出来再捕获
int b = base + 5;
auto f1 = [b](int x) { return x + b; };

// C++14: 直接在捕获列表里算
auto f2 = [b = base + 5](int x) { return x + b; };
```
<!-- cpp-check-after:
return f1(1) != 16 || f2(1) != 16;
-->

`f2` 里的 `b` 是 lambda 自己的成员, 之后改外层的 `base` 不会影响它 —— 和按值捕获的行为一致, 但初始化来源可以是任意表达式

### 捕获时移动

这是初始化捕获最不可替代的场景: 只能移动的类型(`unique_ptr`)、或者拷贝代价很高的对象, 可以通过移动初始化捕获让闭包接管它们；若只借用，也可捕获引用，但须保证生命周期

<!-- cpp-check: std=c++14 headers=memory,utility scope=main mode=run -->
```cpp
struct Counter { int value = 0; };
auto owner = std::make_unique<Counter>();
owner->value = 7;

auto read_owner = [c = std::move(owner)]() {
    return c->value;          // c 是 unique_ptr<Counter>, 已经移进 lambda
};

read_owner();                 // 7
// owner 现在是 nullptr
```
<!-- cpp-check-after:
return owner != nullptr || read_owner() != 7;
-->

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

## 二、对照 STL 中的普通捕获

仓库内置 [`xpolymorphic_allocator.h`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/xpolymorphic_allocator.h#L288-L297) 的 construct 实现使用 `[_Ptr]` 捕获构造目标指针，并在泛型参数包中转发构造实参。这是普通按值捕获，不是初始化捕获；它不负责目标对象的所有权。

判断 init-capture 要看捕获列表中是否出现初始化器，例如 `[owner = std::move(owner)]` 或 `[&member = obj.member]`。前面的 unique_ptr 示例直接展示了前一种用法。

## 三、注意事项

### 初始化捕获可以按值，也可以按引用

`[x = expr]` 按值初始化捕获成员，可以直接构造、拷贝或移动；`[&r = expr]` 是按引用初始化捕获，不需要额外的 std::ref 包装:

```cpp
int v = 1;

auto by_value = [x = v]() mutable { x = 2; };   // 改的是 lambda 的拷贝
auto by_ref   = [&r = v]() { r = 3; };          // 显式捕获引用
```

第二种 `[&r = v]` 就是引用形式的 init-capture；它不会延长 v 的生命周期，也是「给引用起个名字」的惯用写法, 常用于捕获 `this->member` 但不捕获整个 `this`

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

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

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
