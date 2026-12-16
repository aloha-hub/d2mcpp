<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../cpp11/27-smart-pointers.html
[English]: ./27-smart-pointers.html

# 智能指针 - smart pointers

> **Translation pending / 待翻译**
>
> 中文原版见 [智能指针 - smart pointers](../../cpp11/27-smart-pointers.html)。
>
> Exercise code is already available under `src/en/cpp11/tests/27-smart-pointers/` (identical to the
> Chinese version); reference solutions live in `solutions/tests/cpp11/27-smart-pointers/`.

```
d2x checker smart-pointers
```

## Pimpl across translation units

C++11 provides unique_ptr. The factory make_unique arrives in C++14. Empty deleters often cost no additional space, but the exact size depends on the implementation. See [factory initialization](../cpp14/08-make-unique.md).

Here the client sees only a forward declaration. Define the destructor where the implementation type is complete. Move assignment may dispose of a previous resource. Declaring a destructor suppresses implicit move generation, so declare the desired move operations too.

<!-- cpp-check: std=c++11 files=split mode=run -->
```cpp
// file: meter.hpp
#pragma once
#include <memory>
class Meter {
    struct State;
    std::unique_ptr<State> state;
public:
    Meter();
    ~Meter();
    Meter(Meter&&) noexcept;
    Meter& operator=(Meter&&) noexcept;
    int read() const;
};
// file: meter.cpp
#include "meter.hpp"
struct Meter::State { int value = 42; };
Meter::Meter() : state(new State) {}
Meter::~Meter() = default;
Meter::Meter(Meter&&) noexcept = default;
Meter& Meter::operator=(Meter&&) noexcept = default;
int Meter::read() const { return state->value; }
// file: client.cpp
#include "meter.hpp"
#include <utility>
int main() {
    Meter a, b;
    Meter c(std::move(a));
    b = std::move(c);
    return b.read() != 42;
}
```

The final read uses the owner. Calling read on the moved-from objects would dereference an empty pointer.
