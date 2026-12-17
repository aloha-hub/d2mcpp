<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../changelog.html
[English]: ./changelog.html

# d2mcpp Changelog

## 2026/12

**2026/12/17 · Advanced labs and workbook**

Added a second exercise in 30 lessons with traces, failure analysis, recovery cases and bilingual consistency checks. The Chinese workbook points to pages in the accompanying edition.

- [Book](./base/advanced.md) · [Code](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/templates/tests)


**2026/12/16 · Template programming, advanced concurrency and projects**

Added 18 template labs, nine concurrency experiments and eight projects. Existing IDs remain valid. New regressions reject plausible wrong answers for shared locks, expression detection, mailbox waiting and cooperative cancellation. Run with `--tsan` for sanitizer checks.

- [Lab guide](./base/labs.md) · [Templates](./templates/00-template-basics.md) · [Ordering](./concurrency/16-memory-orders.md) · [Projects](./projects/00-smart-pointer.md)

**2026/12/16 · Templates, modern library facilities and concurrency protocols**

Added 16 bilingual lessons and exercises, a reading map for both books, standard-specific checks and a Chinese PDF build.

- Book · [2026/12/16](./base/reading-map.md)
- Code · [2026/12/16](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests)

**Proxy types and thread-safe const (Items 6 / 16) - final two chapters**

Adds proxy types with the explicitly typed initializer idiom (the `vector<bool>` trap) and thread-safe const member functions (mutable cache races, atomic vs mutex). All 42 Items of the book are now covered.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/42-auto-proxy-types.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**Concurrency, 6 chapters (Effective Modern C++ Items 35-40)**

Adds the concurrency section: task-based programming, launch policy, make std::thread unjoinable on all paths, future destructor behavior, void futures for one-shot events, and atomic vs volatile.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/36-task-based.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**const_iterator, move trade-offs, forwarding failures and 5 more (Effective Modern C++ Items 13/29/30/31/33/34/41/42)**

Adds: prefer const_iterator, be clear about move operations, forwarding failures, avoid default capture, lambda over std::bind, pass by value, and prefer emplacement.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/29-const-iterator.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests) - 2026/12/15

**Deduction, smart pointers and 3 more chapters (following Effective Modern C++)**

Fills the gaps by walking the book's Item list: template type deduction, universal-reference overload pitfalls, special member generation rules, smart pointers (including Pimpl), and list-initialization pitfalls.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/24-template-type-deduction.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp11) - 2026/12/15

**Template toolkit and remaining C++11 language basics (6 chapters)**

Fills in the previously missing lambda, templates, SFINAE, perfect forwarding, static_assert, and range-for / noexcept chapters. Each ships with exercises and reference solutions.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/18-lambda.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp11/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp11) - 2026/12/15

**C++14 gains relaxed constexpr**

C++11's constexpr only allowed a single return with recursion; C++14's local variables, loops and multi-statement bodies had no chapter. Added.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp14/06-relaxed-constexpr.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp14/tests/06-relaxed-constexpr/0.cpp) - 2026/12/15

**C++17 core language features (12 chapters)**

New C++17 section: structured bindings, if constexpr, inline variables, nested namespaces, CTAD, fold expressions, auto non-type template parameters, aggregates with NSDMI, attributes, constexpr lambdas, numeric literals, explicit operator bool. Each chapter ships with exercises and reference solutions; the English chapters are currently placeholders (exercise code is ready, comments pending translation).

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp17/00-structured-bindings.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp17/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp17) - 2026/12/15

**C++14 expanded to 6 chapters**

Beyond generic lambdas: decltype(auto), return type deduction, lambda init capture, variable templates, and generic lambdas with parameter packs.

- `Book`: [en](https://mcpp-community.github.io/d2mcpp/en/cpp14/01-decltype-auto.html) - 2026/12/15
- `Code`: [en](https://github.com/mcpp-community/d2mcpp/tree/main/src/en/cpp14/tests) / [solutions](https://github.com/mcpp-community/d2mcpp/tree/main/solutions/tests/cpp14) - 2026/12/15

**C++11 - 13 - long long: fix leftover compile error**

The exercise file contained a stray invalid line, which made it a syntax error rather than a fill-in-the-blank task. Restored the intended teaching shape (`int` cannot hold 7.8e9, so it needs `long long`).

- `Code`: [en](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/cpp11/tests/13-long-long/1.cpp) - 2026/12/15

## 2026/10

**Install dependencies from the course manifest**

Get the course before running `xlings install -y` to install the versions pinned in `.xlings.json`. Align update instructions and verify both Git and d2x downloads in CI. Check upstream latest independently of course dependency upgrades.

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/21
- `Code`: [first-use CI](https://github.com/mcpp-community/d2mcpp/blob/main/.github/workflows/fresh-install.yml) - 2026/10/21

**d2x upgrade and cold-start diagnostics**

Upgrade d2x to 2026.10.21.1 and verify the selected executable; bound first Provider startup separately, show preparation and retain raw logs.

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/20
- `Code`: [first-use CI](https://github.com/mcpp-community/d2mcpp/blob/main/.github/workflows/fresh-install.yml) - 2026/10/20

**Environment upgrade and first-use validation**

Pin mcpp 2026.10.17.1, add platform setup scripts and fresh/legacy environment checks, and update the Codespaces entry point.

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/base/chapter_1.html) / [en](https://mcpp-community.github.io/d2mcpp/en/base/chapter_1.html) - 2026/10/19
- `Code`: [setup](https://github.com/mcpp-community/d2mcpp/tree/main/scripts) / [environment recovery](https://github.com/mcpp-community/d2mcpp/blob/main/docs/environment.md) - 2026/10/19

## 2025/11

---

**C++11 - 13 - long long - 64-bit Integer Type**

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/13-long-long.html) / [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/13-long-long.html) - 2025/11/03
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/13-long-long-0.cpp) / [en](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/en/cpp11/13-long-long-0.cpp) - 2025/11/03

**C++11 - 12 - nullptr - Pointer Literal**

- `Book`: [zh](https://mcpp-community.github.io/d2mcpp/cpp11/12-nullptr.html) / [en](https://mcpp-community.github.io/d2mcpp/en/cpp11/12-nullptr.html) - 2025/11/02
- `Code`: [zh](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/12-nullptr-0.cpp) / [en](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/en/cpp11/12-nullptr-0.cpp) - 2025/11/02

## 2025/09

---
**C++11 - 11 - Inherited Constructors**

- **video:** [Bili](https://www.bilibili.com/video/BV1bspBzFEEC) / [Youtube](https://youtu.be/p7vbY8XUKnY?si=GZUn9GSW68aU94A6) / [Code](https://github.com/mcpp-community/d2mcpp/blob/main/videos/cpp11/11-inherited-constructors.py)

## 2025/08

---
**C++11 - 11 - Inherited Constructors**

- **[code-0](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-0.cpp) / [code-1](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-1.cpp) / [code-2](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/11-inherited-constructors-2.cpp)** - 2025/08/29
- **[book](https://mcpp-community.github.io/d2mcpp/cpp11/11-inherited-constructors.html)** - 2025/08/28
- **video** - todo

---
**C++11 - 10 - Delegating Constructors**

- **[video](https://www.bilibili.com/video/BV1zft3zSEER) / [anim-code](https://github.com/mcpp-community/d2mcpp/blob/main/videos/cpp11/10-delegating-constructors.py)** - 2025/08/04
- **[code-0](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/10-delegating-constructors-0.cpp) / [code-1](https://github.com/mcpp-community/d2mcpp/blob/main/dslings/cpp11/10-delegating-constructors-1.cpp)** - 2025/08/02
- **[book](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp11/10-delegating-constructors.md)** - 2025/08/01

**Practice Detection Command**

```bash
d2x checker delegating-constructors
```
