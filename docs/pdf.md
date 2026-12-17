# d2mcpp 课程架构与 PDF 构建

## 从一节课到一次检查

项目把课程按标准分成 `cpp11`、`cpp14`、`cpp17` 三个工程，另有 `intro`、[模板](../book/src/templates/00-template-basics.md)、并发和[综合项目](../book/src/projects/00-smart-pointer.md)。每组练习本身就是 mcpp 的测试。模板横跨各个版本，[模板路线与两书对照](../book/src/base/reading-map.md) 通过链接组织先修关系，原目录保留，已有练习 ID 与学习进度可以继续使用。

| 层次 | 维护位置 | 如何配合 |
| --- | --- | --- |
| 阅读与导航 | [中文目录](../book/src/SUMMARY.md)、[英文目录](../book/en/src/SUMMARY.md) | 两套 mdBook 章节使用同一主题目录名 |
| 练习 | `src/<工程>/tests/<主题>/`、`src/en/<工程>/tests/<主题>/` | 两种语言共用题目逻辑，学生填空后移除等待语句 |
| 答案 | [solutions/tests](../solutions/tests) | 按工程、主题、题号匹配，独立运行，无需改写学习者文件 |
| 检测 | [mcpp 工作区](../mcpp.toml)、[练习发现](../d2x/buildtools/src/discovery.cppm) | Provider 从路径生成 ID，`.d2x.json` 选择语言，`d2x` 库提供检查点 |
| 文档测试 | [示例检查说明](documentation-testing.md) | 文章标注代码按目标标准与 C++23 检查，练习模块统一使用 C++23 |
| 纸面版 | [构建脚本](../scripts/build-pdf.cjs)、[打印样式](../scripts/print.css) | 从中文目录与 mdBook 页面生成，使用本地练习路径和页内跳转 |

以 `cpp17-15-apply-invoke-0` 为例，阅读 [apply 与 invoke](../book/src/cpp17/15-apply-invoke.md)，改动 [0.cpp](../src/cpp17/tests/15-apply-invoke/0.cpp)，独立对照[参考实现](../solutions/tests/cpp17/15-apply-invoke/0.cpp)。`d2x checker cpp17-15-apply-invoke-0` 进入指定练习。`mcpp test -p solutions 15-apply-invoke` 只运行对应参考答案。

## 内容范围

| 工程 | 技术主题 | 专题练习 | 主题举例 |
| --- | ---: | ---: | --- |
| C++11 | 47 | 89 | 推导诊断、依赖名、标签分发 |
| C++14 | 11 | 15 | 独占工厂、下标序列、读写快照 |
| C++17 | 17 | 20 | if 初始化与 optional、string_view、void_t、apply 与 invoke、variant |
| 模板 | 18 | 26 | 约束、类型列表、CRTP、策略与表达式模板、定宽报表 |
| 并发 | 25 | 33 | 原子操作、节点回收、工作窃取、并行算法、TSan |
| 综合项目 | 8 | 16 | 所有权、函数包装、元组、线程池、缓存、日志、消息和 ATM |

[专题指南](../book/src/base/labs.md)提供先修建议和验收场景。126 个技术主题对应 199 道练习，加上 1 道环境入门题共 200 道。中文讲义收录使用说明、版本速查、两书对照和所有技术章节，省去网页首页、社区活动、更新日志和重复导航。例子中的标准库实现片段取自 [MSVC STL 快照](../msvc-stl/SOURCE.md)。两本参考 PDF 无需放入仓库。并发版本区别见[模块说明](concurrency.md)。

## 构建

在项目根目录先按[环境说明](environment.zh.md)准备 mcpp、mdBook。生成讲义需要 Node.js、Chrome 和支持中文的本地字体（例如苹方或 Noto Sans CJK SC）。以下命令把打印依赖放到已忽略的构建目录中。

```bash
npm install --prefix target/pdf-tools --no-save playwright@1.62.1 pdf-lib@1.17.1
NODE_PATH="$PWD/target/pdf-tools/node_modules" node scripts/build-pdf.cjs
```

已能加载这两个 Node 模块时直接执行 `node scripts/build-pdf.cjs`。若使用独立 Chromium，设置 `PDF_CHROMIUM` 为浏览器可执行文件的绝对路径。本次构建同时生成[完整讲义](../output/pdf/d2mcpp-zh.pdf)和[进阶练习册](../output/pdf/d2mcpp-labs-zh.pdf)。生成时关闭网络资源加载，先读取排版后的章节目标，再回填目录页码，第二次打印复核所有目标。更换字体或浏览器可能改变总页数。

## 讲义与练习册的对应关系

[进阶索引](../book/src/base/advanced.md)按练习册出现的顺序列出 30 题和完整检查命令。每题保留原来的 0.cpp，新增的 1.cpp 采用相同的检查器协议。讲义收录完整示例，练习册只排印未填空的题目和验收代码。为保持题面干净，请用未填写进阶题的课程副本制作练习册，保留个人练习目录。

练习册每题开头标出讲义中进阶实验本身的页码。若更换字体或增加例子，请一起重新生成并分发两份 PDF。练习册省略通用 main 入口，用编号空位代替源文件中的 D2X_YOUR_ANSWER。

## 维护检查

```bash
python3 scripts/ci/check-project.py
python3 scripts/ci/doc-examples.py --report target/doc-examples.json
python3 -m unittest discover -s scripts/ci -p 'test_*.py'
mcpp test -p solutions
mcpp run -q -p d2x/buildtools -- exercises
bash book/build.sh
```

新增主题时同步中英文、答案与两个目录。每次更新正文或题目后重新构建讲义。检查正文代码换行、跨页表头和目录跳转，尤其留意长模板参数列表及大段并发代码。一般回归测试只覆盖指定场景，无法证明任意调度下都不存在竞争。
