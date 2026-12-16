<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./35-emplace.html
[English]: ../en/cpp11/35-emplace.html

# 优先使用 emplace 而非 insert - prefer emplacement

> [规则与版本速查](../base/language-rules.md)：练习使用 C++23，示例中的后续标准能力另行标注。

`push_back(value)` 接受一个**已经构造好的对象**; `emplace_back(args...)` 接受**构造这个对象所需的参数**。这个差别听起来很小, 但它意味着 `emplace` 可以在容器内部直接构造元素, 省掉一次临时对象的创建与销毁

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/container/vector/emplace_back) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/35-emplace.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/35-emplace/0.cpp) |  |

**一次插入到底发生了什么?**

```cpp
std::vector<std::string> vs;
vs.push_back("xyzzy");
```

看起来很简单, 实际发生:

1. `"xyzzy"` 类型是 `const char[6]`, 与 `push_back` 要求的 `std::string` 不匹配
2. 于是编译器创建一个**临时 `std::string`** ← 第 1 次构造
3. 临时对象(右值)传给 `push_back(T&&)`
4. 在容器内存里**移动构造**出一个元素 ← 第 2 次构造
5. `push_back` 返回后, 临时对象**销毁** ← 1 次析构

而 `emplace_back("xyzzy")` 把 `"xyzzy"` 直接转发给容器内的构造函数, 上面 2、4、5 三步全都没有

## 一、基本用法

### 省掉临时对象

<!-- cpp-check: std=c++11 headers=vector,string scope=main mode=run -->
```cpp
std::vector<std::string> vs;

vs.push_back("xyzzy");      // 临时 string + 移动进容器
vs.emplace_back("xyzzy");   // 直接在容器里构造
```
<!-- cpp-check-after:
return vs.size() != 2 || vs[0] != "xyzzy" || vs[1] != "xyzzy";
-->

### 多参数构造

`emplace` 的真正优势在于能一次传多个参数:

```cpp
vs.emplace_back(50, 'x');   // 构造 50 个 'x' 的字符串
```

`push_back` 做不到这件事 —— 它只接受一个对象, 必须先在别处构造好:

```cpp
vs.push_back(std::string(50, 'x'));
```

### 完整的 emplace 家族

| insertion | emplacement |
| --- | --- |
| `push_back` | `emplace_back` |
| `push_front` | `emplace_front` |
| `insert` | `emplace` |
| `insert(pos, ...)`(关联容器带提示) | `emplace_hint` |
| `insert_after`(`forward_list`) | `emplace_after` |

### 传入容器元素类型时, 两者等价

```cpp
std::string queen("Donna Summer");
vs.push_back(queen);        // 拷贝构造
vs.emplace_back(queen);     // 也是拷贝构造 —— 没有临时对象可省
```

这种场景下 `emplace` 不是「更好」, 只是「不更差」。所以规则不是「一律用 emplace」, 而是**知道它什么时候有优势**

## 二、什么时候 emplace 真的更快

需要同时满足三个条件:

### 1. 值是通过构造函数添加到容器, 而不是赋值

```cpp
vs.emplace_back("xyzzy");   // 构造 → 有优势
vec[0] = "xyzzy";           // 赋值 → emplace 与此无关
```

### 2. 传入的参数类型与容器元素类型不同

```cpp
vs.emplace_back("xyzzy");        // const char[6] != std::string → 省掉临时对象
vs.emplace_back(queen);          // std::string == std::string → 无区别
```

### 3. 容器不检查重复

对 `std::set` / `std::map` / `unordered_*` 这类不允许重复的容器, `emplace` 可能会先构造出节点再发现重复然后销毁 —— 这时代价反而更高

```cpp
std::set<std::string> s;
s.emplace("xyzzy");    // 若已存在, 构造 + 销毁白做
s.insert("xyzzy");     // 先转换构造临时 string，再调用 insert，不能据此说省掉 string 构造
```

对关联容器应比较同一类输入的实际成本。map 的 try_emplace（C++17）可在键已存在时避免构造 mapped value，但函数实参表达式仍先求值。

## 三、真实案例 - STL 中的 emplace 实现

> 印证该特性在生产级代码中的真实用法. 代码取自仓库内置的 MSVC STL 引用基底 [`msvc-stl/`](https://github.com/mcpp-community/d2mcpp/tree/main/msvc-stl)(源文件 [`stl/inc/vector`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/vector) 与 [`stl/inc/memory`](https://github.com/mcpp-community/d2mcpp/blob/8146b9c/msvc-stl/stl/inc/memory));`_CONSTEXPR20` / `_STD` 等为库内部宏, 阅读时可忽略

### emplace_back 如何避免临时对象

`emplace_back` 的内部实现直接把参数转发给「在容器内存里构造元素」的辅助函数:

```cpp
// MSVC STL · stl/inc/vector (有删节)
_CONSTEXPR20 decltype(auto) emplace_back(_Valty&&... _Val) {
```

关键在 `_Valty&&...` 这个参数包 —— 它是转发引用, 保证实参的值类别原样传递下去。这就是 `emplace` 能「直接构造」的技术基础, 而它依赖的正是 [完美转发](./20-perfect-forwarding.md)

### 底层构造工具 _Construct_in_place

```cpp
// MSVC STL · stl/inc/memory (有删节)
auto _Construct_fn = [this](auto&&... _Args_) {
    _STD _Construct_in_place(*_Ptr, _STD forward<decltype(_Args_)>(_Args_)...);
};
```

这个辅助函数在**已分配但未初始化的内存**上直接调用构造函数(placement new 的封装)。参数包被原样转发, 中间没有任何临时对象 —— 这就是 `emplace` 省掉的那一步

### 为什么 push_back 依然存在

`push_back` 没有被弃用, 因为:

- 大部分调用传的就是元素类型, `emplace_back` 没有优势
- `emplace` 使用转发引用, 可能接受「本不该被接受」的隐式转换, 造成意外
- `push_back` 的意图更明确(「放入这个对象」)

> 小结: `emplace` 不是「新的一定更好」, 而是「在特定条件下省一次构造」. 判断条件很明确: 靠构造函数添加、参数类型与元素类型不同、容器不检查重复. 三条都满足时换用 `emplace`, 否则两者差别不大

## 四、注意事项

### 先建立资源所有权，再插入容器

v.emplace_back(new T) 若在构造拥有资源的元素前发生分配异常，裸资源可能未被接管。应先构造 RAII 对象，例如 C++14 的 v.push_back(std::make_unique<T>())；已有资源所有者的那个临时对象保障了异常清理，不能为省一次移动而丢掉所有权保护。

### emplace 会接受不该接受的参数

这是 `emplace` 最危险的地方。因为它用完美转发, **任何**能构造出元素的参数都会被接受:

```cpp
std::vector<std::regex> v;

v.push_back(nullptr);    // 编译错误: nullptr 不能转成 regex
v.emplace_back(nullptr); // 编译通过! 但运行期抛异常(或 UB)
```

原因: `std::regex` 有一个接受 `const char*` 的构造函数, `nullptr` 能匹配它, 而该构造函数要求指针非空。`emplace` 直接把这个非法实参转发进去, 于是编译期检查被绕过

**建议**: 对这类「构造函数接受指针」的类型, 优先用 `push_back`, 保持编译期类型检查

### emplace 与初始化列表

```cpp
// vs.emplace_back({1, 2, 3});   // 错误: 花括号无法推导
```

`emplace` 走完美转发, 于是继承了 [完美转发的失败情形](./31-forwarding-failures.md) —— 花括号实参推导不出来。需要用 `push_back` 或显式构造

### 关联容器的重复检查

如前所述, 对 `set` / `map`, `emplace` 在「元素已存在」时可能白做构造 + 销毁。**实测后再决定**

### emplace 不代表「一定更快」

如果传入的就是元素类型的左值, `emplace_back(queen)` 和 `push_back(queen)` 完全一样(都是一次拷贝构造)。不要以为换个函数名就变快了

### 引用失效与迭代器

`emplace_back` 和 `push_back` 一样可能触发扩容, 导致迭代器与引用失效。这一点两者没有区别

## 五、练习代码

### 练习代码主题

- 0 - [emplace — push_back 的临时对象 / emplace_back 的直接构造 / 多参数](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/35-emplace/0.cpp)

### 练习代码自动检测命令

[准备环境与运行练习](../base/chapter_1.md#0-获取并准备环境)：按项目配置安装工具版本，再运行下方检测命令。

```
d2x checker emplace
```

### 练习交流讨论

- [本章练习讨论帖](https://forum.d2learn.org/category/20)

## 特性演进 / Feature Evolution

> **引入标准**:`emplace` 系列为 C++11
> **后续优化**:
> - **C++17**:`try_emplace` 为 `map` / `unordered_map` 提供「键不存在才构造值」的语义, 避免白构造
> - **C++17**:`insert_or_assign` 补充「存在则赋值」的需求
> - **C++23**:`std::vector::emplace_back` 的 constexpr 支持扩展
>
> **教学提示**:本课练习用构造/移动计数来量化差异; 实际项目中应结合基准测试判断, 而非盲目替换

## 六、其他

- [交流讨论](https://forum.d2learn.org/category/20)
- [d2mcpp教程仓库](https://github.com/mcpp-community/d2mcpp)
- [mcpp-community 社区](https://github.com/mcpp-community)
- [教程视频列表](https://space.bilibili.com/65858958/lists/5208246)
- [教程支持工具-xlings](https://github.com/openxlings/xlings)
- [教程检测工具-d2x](https://github.com/d2learn/d2x)
