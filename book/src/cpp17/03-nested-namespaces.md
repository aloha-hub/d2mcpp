<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./03-nested-namespaces.html
[English]: ../en/cpp17/03-nested-namespaces.html

# 嵌套命名空间定义 - nested namespaces

C++17 允许把多层命名空间压缩成一行: `namespace a::b::c { ... }`. 它等价于三层嵌套的 `namespace`, 只是少了两层缩进和大括号. 这条改动很小, 但深层命名空间的代码可读性改善很明显

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/language/namespace) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/03-nested-namespaces.md) | [视频解读]() | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/03-nested-namespaces/0.cpp) |  |

**为什么引入?**

- 大型项目里命名空间动辄三层以上, 嵌套写法会带来大量缩进, 代码主体被推到右边
- 每个 `namespace` 都要配一个 `}`, 深层嵌套时容易漏掉或多写
- 内联命名空间(inline namespace)的嵌套更是又长又容易写错

**和旧写法的区别?**

- 旧写法是**嵌套定义**: 每层一个 `namespace xxx {`, 结束时逐层 `}`
- 新写法是**单行限定**: `namespace a::b::c { ... }`, 一个 `}` 收尾
- 语义完全等价, 作用域规则、名字查找、可见性都不变 —— 这是纯语法糖

## 一、基础用法和场景

### 基本写法

```cpp
// C++14 及之前
namespace mcpp {
namespace detail {
namespace math {

int square(int x) { return x * x; }

}  // namespace math
}  // namespace detail
}  // namespace mcpp

// C++17
namespace mcpp::detail::math {

int square(int x) { return x * x; }

}
```

两者编译结果完全一致, 使用方式也一致: 都是 `mcpp::detail::math::square(7)`

### 给已有命名空间追加内容

嵌套写法也可以用来在**已存在的**命名空间中添加内容, 效果与旧写法相同:

```cpp
namespace mcpp::detail::math {
    int cube(int x) { return x * x * x; }
}

namespace mcpp::extra {
    constexpr int answer = 42;
}
```

`mcpp` 和 `mcpp::detail` 不必事先声明 —— 嵌套写法会逐层打开(必要时创建)每一级命名空间

### 与 using 配合

```cpp
using namespace mcpp::detail;
math::square(5);      // 25
```

引入中间层后, 使用方仍可以只写剩下的部分, 没有必要每次都写完整路径

### 内联命名空间

版本化命名空间常用 `inline namespace v1 { ... }`. 嵌套写法同样适用:

```cpp
namespace mcpp::v1 {
    inline namespace detail {
        int f() { return 1; }
    }
}
```

`inline` 语义不受嵌套简写影响 —— 仍然是「内联命名空间的成员可以直接在外层访问」

## 二、真实案例 - STL 中的命名空间组织

> MSVC STL 的实现大量使用 `_STD_BEGIN` / `namespace ranges` 这类宏与嵌套命名空间来组织代码, 但它的源码为了兼容 C++14 编译环境, 仍主要采用传统嵌套写法. 因此本章不引用逐字 STL 片段 —— 这条特性是纯语法简化, 标准库实现本身并不依赖它

> 小结: 嵌套命名空间定义不改变任何语义, 它优化的只有读者和写者的认知负担. 这类「纯糖」特性的价值, 恰恰体现在代码评审时少掉的那几十行缩进

## 三、注意事项

### C++17 之前不可用

`namespace a::b { }` 在 C++14 及更早是语法错误. 需要兼容旧标准时只能退回逐层嵌套

### 不能省略任何一层

```cpp
namespace a::c { }    // 打开 a::c
```

这不会「在 a::b 下面创建 c」—— 每一级都是独立的名字, 路径必须写全

### 定义必须从最外层开始

```cpp
namespace mcpp::detail::math { }   // ok, 从 mcpp 开始
// namespace detail::math { }      // 会失败: 没有外层 mcpp 上下文
```

如果当前已经在一个命名空间内部, 嵌套写法是**相对的**:

```cpp
namespace mcpp {
    namespace detail::math {   // 等价于 mcpp::detail::math
    }
}
```

### 不要用它代替前置声明

嵌套写法会**创建**缺失的命名空间。所以如果你本想「往已经存在的 `a::b` 里加东西」却手打成了 `a::bb`, 编译器不会报错, 而是悄悄创建一个新的空命名空间 —— 症状是「我明明写了这个函数, 为什么找不到」. 遇到这类问题先核对路径拼写

### 匿名命名空间不能用简写

```cpp
// namespace ::detail { }   // 错误
namespace { int internal = 0; }   // 匿名命名空间仍用传统写法
```

简写只适用于有名字的命名空间层级

## 四、练习代码

### 练习代码主题

- 0 - [嵌套命名空间 — 单行定义 / 追加内容 / using 配合](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/03-nested-namespaces/0.cpp)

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
d2x checker nested-namespaces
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
