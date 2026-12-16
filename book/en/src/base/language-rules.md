# Rules and standard versions

[Template path and reading map](./reading-map.md)

The exercise toolchain uses C++23. A chapter directory identifies its main topic's introduction, not the minimum standard of every later-library example or implementation excerpt.

Read template basics and deduction before forwarding and SFINAE. Distinguish declared types, expression value categories and object lifetimes. A preserved reference does not automatically extend a temporary lifetime. Constant arguments do not force a constexpr function call into constant evaluation.

| Feature | Standard |
| --- | --- |
| auto, decltype, explicit operator bool, fixed-underlying enums | C++11 |
| decltype(auto), generic lambdas, init-capture, variable templates, binary literals, digit separators | C++14 |
| make_unique, enable_if_t, nonmember cbegin/cend, aggregates with NSDMI | C++14 |
| constexpr lambdas, folds, inline variables, CTAD, trait _v, std::void_t | C++17 |
| index_sequence, shared_timed_mutex, shared_lock | C++14 |
| if initializers, prvalue direct construction, optional, variant, string_view, apply, invoke | C++17 |
| aggregate CTAD, jthread, bind_front, constexpr bind | C++20 |
| bind_back and the newer implicit-move rules | C++23 |

N3922's single-element auto direct-list deduction fix is commonly applied retroactively in old standard modes. In C++20 a user-declared constructor prevents aggregate status, and implicit this capture through [=] is deprecated rather than removed.

std::mutex and std::atomic<int> are neither copyable nor movable. A moved-from string remains valid but is not required to be empty. Vector move assignment's exception specification depends on allocator properties. A final shared_future releasing an unfinished async shared state may still wait.

The [Chinese rules and examples](../../base/language-rules.html) include separately labelled success/failure snippets checked by CI. This page summarizes the shared rules while individual pending translations remain explicitly marked in the table of contents.
