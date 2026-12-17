# 文档示例检查

在仓库根目录运行：

```bash
python3 scripts/ci/doc-examples.py
python3 -m unittest discover -s scripts/ci -p 'test_doc_examples.py'
```

检查器支持 GCC 和 Clang；可通过 `CXX` 指定编译器及其必要参数。它同时检查代码块声明的标准和 C++23，不因本机缺少某项语言能力而静默跳过。需要使用支持对应特性的编译器。

开始前会编译、链接并运行一个异常传递探针，确认编译器、头文件和运行库能配合工作。自定义 CXX 尤其要使用匹配的 C++ 运行库；例如混用 LLVM 包中的头文件与另一版本的 libc++，不能通过仅编译检查证明运行环境正确。探针失败会直接停止，不会让环境错误变成某个反例的“预期失败”。POSIX 平台自动加入 -pthread。

每个 `book/src/cpp*` 中文技术章节以及模板、并发、综合项目章节至少要有一个标注的成功示例。新增章节时应同步加入目录和一个有意义的检查，不能只添加必定失败的代码块来满足覆盖率。默认只编译，只有显式标记 `mode=run` 的安全示例才执行；悬垂、数据竞争、故意终止和可能永不结束的反例保持仅编译。

检查覆盖所标注的代码与断言，不等于所有代码块都已验证；一次运行通过也不能证明不存在未定义行为或数据竞争，生命周期和内存模型仍需审查。

## 基本标注

````markdown
<!-- cpp-check: std=c++14 expect=pass -->
```cpp
constexpr int square(int n) { return n * n; }
static_assert(square(3) == 9, "value");
```
````

`std` 是该完整代码块的标准版本；`expect` 默认 pass。上例会在 C++14、C++23 各检查一次。`reject=c++11` 可补充旧标准应拒绝的检查。若行为随标准改变，可用 `expect23=fail` 或 `expect23=pass` 覆盖新标准预期。例如有 user-declared 默认构造的类，在 C++17 可为聚合，在 C++23 则不满足聚合条件。

反例用 `expect=fail`，并建议提供 `diagnostic="deleted|matching"` 等跨编译器可用的错误关键词，避免因不相关错误而误通过。缺头文件、编译器参数错误、进程崩溃或超时属于检查失败，不算预期的语言拒绝。

## 片段上下文与语义断言

不少章节代码是放在函数体中的片段。`scope=main` 会把代码和后置断言包进 main；`headers` 补充它原本依赖的标准头文件。后置断言与代码块相邻，直接引用其中的名字，避免另抄一份实现作为测试。

````markdown
<!-- cpp-check: std=c++11 headers=vector,type_traits scope=main mode=run -->
```cpp
std::vector<int> values{1, 2};
auto& first = values[0];
first = 7;
```
<!-- cpp-check-after:
static_assert(std::is_same<decltype(first), int&>::value, "reference");
return values[0] != 7;
-->
````

后置检查不会渲染到电子书中。独立函数、模板等应保留全局作用域；不要用 scope=main 包裹函数模板。代码含有 main 时也不要再次包装。

`mode=compile`（默认）只检查编译；`mode=link` 还会链接，可验证 ODR-use 缺定义等问题；`mode=run` 要求成功构建后退出码为 0，并有执行超时。旧标准的预期拒绝即使位于 run 示例中也不会执行。

## 多个翻译单元

使用 `files=split` 和 `// file: ...` 把一个代码块拆成多个文件；其中至少两个 .cpp 文件。适合检查 inline、内部链接和头文件定义的规则。选择 mode=link 或 run，才能验证链接与跨文件对象身份。示例见 [内联变量章节](../book/src/cpp17/02-inline-variables.md)。

拆分示例应自己包含头文件、main 和检查，不再使用 scope、headers 或后置断言。文件名必须留在示例目录中，不允许绝对路径、上级目录或重复文件。

## 输出与 CI

```bash
python3 scripts/ci/doc-examples.py --jobs 4 --report /tmp/d2mcpp-doc-examples.json
```

JSON 报告列出每个章节的示例数、每个标准的检查结果、模式和失败诊断。电子书工作流使用 GCC、Clang 分别执行，并保存报告。修改代码块、标注或检查器后，至少运行对应的文档检查；不要把未经验证的有意错误示例标成成功。

## 错误答案与动态检查

```bash
python3 -m unittest discover -s scripts/ci -p 'test_*.py'
CXX=clang++ python3 scripts/ci/doc-examples.py --tsan --jobs 2 --report target/tsan.json
```

第一条命令同时核对三个专题的双语代码、题目和答案。`test_exercise_contracts.py` 用四组可编译或能触发指定诊断的错误填法，分别验证锁模式、引用限定、等待谓词和广播。错误填法必须因目标断言而失败，编译错误、超时或异常信号不会冒充运行期的预期拒绝。该测试从未填空版本提取代码，课程维护时应在干净副本运行。

第二条命令对并发和项目中标注为可运行的成功示例启用 ThreadSanitizer。它也检查编译器和运行库，环境不支持时明确失败。JSON 报告列出实际编译参数与检查结果。动态检测无法证明无竞争，仍须核对线性化点、生命周期和可观察结果。

## 进阶题的一致性检查

在章节中用 `<!-- exercise: 1 -->` 紧接一个标为 `mode=run` 的完整 cpp-check 示例。`test_lab_parity.py` 检查中英文示例、两份练习和参考答案。示例移除 include 和 main 后应与参考答案主体相同。每个单行空位只替换目标表达式，验收代码要保留。链接、编号与检查 ID 还应同步到进阶索引。
