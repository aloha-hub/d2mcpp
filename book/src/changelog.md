<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./changelog.html
[English]: ../en/changelog.html

# d2mcpp更新日志

## 2026/12

**2026/12/17 · 进阶练习与独立练习册**

在 30 节课中增加第 2 道练习。新增时序推演、边界诊断、故障恢复案例和中英文一致性检查。练习册按编号留出作答空间，与同次生成的讲义交叉标页。

- [Book](./base/advanced.md) · [Code](https://github.com/mcpp-community/d2mcpp/tree/main/src/templates/tests)


**2026/12/16 · 模板、并发进阶与综合项目**

新增 18 节模板课、9 节并发实验和 8 个综合项目。保留原练习 ID，补强读写锁、表达式检测、信箱和协作取消的错误答案检查。可单独用 `--tsan` 运行并发和项目示例。

- [专题指南](./base/labs.md) · [模板](./templates/00-template-basics.md) · [内存序](./concurrency/16-memory-orders.md) · [综合项目](./projects/00-smart-pointer.md)

**2026/12/16 · 模板、现代标准库与并发协议**

新增 16 节双语课程与配套练习，补充两书页码对照、按版本编译检查与中文 PDF 构建。

- Book · [2026/12/16](./base/reading-map.md)
- Code · [2026/12/16](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests)

**代理类与 const 线程安全（Item 6 / 16）—— 补齐最后两章**

新增代理类与显式类型初始化（`vector<bool>` 陷阱、`static_cast` 惯用法）与让 const 成员函数线程安全（mutable 缓存竞争、atomic vs mutex）。至此原书 42 个 Item 已全部覆盖。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/42-auto-proxy-types.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**并发 6 章（依据《Effective Modern C++》Item 35–40）**

新增并发章: 基于任务编程、启动策略、std::thread 可汇合、future 析构行为、void future 事件通信、atomic 与 volatile。至此原著 42 个 Item 已覆盖(除无并发外的零星项)。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/36-task-based.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**const_iterator、移动取舍、转发失败等 8 章（依据《Effective Modern C++》）**

补齐 Item 13 / 29 / 30 / 31 / 33 / 34 / 41 / 42: 优先 const_iterator、对移动操作的清醒认识、完美转发的失败情形、避免默认捕获、lambda 优于 std::bind、按值传参、emplace 优先。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/29-const-iterator.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**模板推导与智能指针等 5 章（依据《Effective Modern C++》）**

参照原著的 Item 清单逐条补全空缺: 模板类型推导、通用引用的重载陷阱、特殊成员函数生成规则、智能指针(含 Pimpl)、列表初始化的陷阱。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/24-template-type-deduction.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp11) - 2026/12/15

**模板体系与 C++11 语言基础补全（6 章）**

补齐此前完全缺失的 lambda、模板、SFINAE、完美转发、static_assert、范围 for / noexcept。每章含练习与参考答案。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/18-lambda.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp11) - 2026/12/15

**C++14 补上放宽的 constexpr**

C++11 的 constexpr 只能写「单 return + 递归」, 而 C++14 放宽后的局部变量/循环/多语句一直没有对应章节。本次补齐。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp14/06-relaxed-constexpr.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp14/tests/06-relaxed-constexpr/0.cpp) - 2026/12/15

**C++17 核心语言特性（12 章）**

新增 C++17 段：结构化绑定、if constexpr、内联变量、嵌套命名空间、CTAD、折叠表达式、auto 非类型模板参数、聚合与 NSDMI、标准属性、constexpr lambda、数字字面量、explicit operator bool。每章含练习与参考答案，英文侧现有占位（代码已就绪、注释待翻译）。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp17/00-structured-bindings.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp17/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp17) - 2026/12/15

**C++14 扩充到 6 章**

在泛型 lambda 之外新增 decltype(auto)、返回类型推导、lambda 初始化捕获、变量模板、泛型 lambda 与参数包。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp14/01-decltype-auto.html) - 2026/12/15
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/tree/main/src/cpp14/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp14) - 2026/12/15

**C++11 - 13 - long long：修复残留的编译错误**

练习文件里遗留了一行无效代码，导致该练习不是「待填空」而是「语法错误」。已恢复为原本的教学形态（`int` 装不下 7.8e9，需换成 `long long`）。

- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp11/tests/13-long-long/1.cpp) - 2026/12/15

## 2026/10

**按课程配置安装依赖**

默认先获取课程，再由 `xlings install -y` 安装 `.xlings.json` 固定的版本；统一更新说明，并在 CI 验证 Git 与 d2x 下载路径。上游 latest 检查独立于课程版本升级。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/21
- `Code`: [first-use CI](https://github.com/mcpp-community/d2mcpp/blob/main/.github/workflows/fresh-install.yml) - 2026/10/21

**d2x 最新版联动与冷启动诊断**

升级 d2x 至 2026.10.21.1，核对实际执行版本；首次 Provider 构建单独限时，显示准备进度并保留原始日志。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/20
- `Code`: [first-use CI](https://github.com/mcpp-community/d2mcpp/blob/main/.github/workflows/fresh-install.yml) - 2026/10/20

**练习环境升级与首次使用验证**

统一使用 mcpp 2026.10.17.1，增加跨平台准备脚本、全新安装与旧环境恢复验证，更新 Codespaces 入口。

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/19
- `Code`: [setup](https://github.com/mcpp-community/d2mcpp/tree/main/scripts) / [environment recovery](https://github.com/mcpp-community/d2mcpp/blob/main/docs/environment.zh.md) - 2026/10/19

## 2025/11

---

**C++11 - 13 - long long - 64位整数类型**

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/13-long-long.html) / [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/13-long-long.html) - 2025/11/03
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/13-long-long-0.cpp) / [en](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/en/cpp11/13-long-long-0.cpp) - 2025/11/03

**C++11 - 12 - nullptr - 指针字面量**

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/12-nullptr.html) / [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/12-nullptr.html) - 2025/11/02
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/12-nullptr-0.cpp) / [en](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/en/cpp11/12-nullptr-0.cpp) - 2025/11/02

## 2025/09

---
**C++11 - 11 - 继承构造造函数**

- **video:** [Bili](https://www.bilibili.com/video/BV1bspBzFEEC) / [Youtube](https://youtu.be/p7vbY8XUKnY?si=GZUn9GSW68aU94A6) / [Code](https://github.com/mcpp-community/d2mcpp/blob/main/videos/cpp11/11-inherited-constructors.py)

## 2025/08

---
**C++11 - 11 - 继承构造造函数**

- **[code-0](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-0.cpp) / [code-1](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-1.cpp) / [code-2](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-2.cpp)** - 2025/08/29
- **[book](https://mcpp-community.github.io/d2mcpp/cpp11/11-inherited-constructors.html)** - 2025/08/28
- **video** - todo

---
**C++11 - 10 - 委托构造函数**

- **[video](https://www.bilibili.com/video/BV1zft3zSEER) / [anim-code](https://github.com/mcpp-community/d2mcpp/blob/main/videos/cpp11/10-delegating-constructors.py)** - 2025/08/04
- **[code-0](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/10-delegating-constructors-0.cpp) / [code-1](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/10-delegating-constructors-1.cpp)** - 2025/08/02
- **[book](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/10-delegating-constructors.md)** - 2025/08/01

**练习检测命令**

```bash
d2x checker delegating-constructors
```
