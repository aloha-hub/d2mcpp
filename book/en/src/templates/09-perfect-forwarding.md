<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../templates/09-perfect-forwarding.html
[English]: ./09-perfect-forwarding.html

# Perfect Forwarding in a Factory

A factory may need to pass both borrowed objects and exclusive resources to a constructor. C++11 forwarding references and parameter packs preserve each argument's lvalue or rvalue status. C++14 `make_unique` supplies the resource.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/forward) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/templates/09-perfect-forwarding.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/09-perfect-forwarding/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Copying every argument by value loses object identity. Moving everything would break constructors that require lvalue references. Both requirements can arise in a single call.

## I. Basic usage and scenarios

Each `Args` is deduced separately. A named parameter expression is an lvalue inside the function. Expanding `std::forward<Args>(args)...` restores the appropriate category for each argument.

<!-- cpp-check: std=c++14 mode=run -->
```cpp
#include <utility>
#include <memory>
#include <string>

struct Job {
    std::string name;
    std::unique_ptr<int> payload;
    Job(const std::string& n, std::unique_ptr<int> p)
        : name(n), payload(std::move(p)) {}
};

template<class Product, class... Args>
Product build(Args&&... args) {
    return Product(std::forward<Args>(args)...);
}

bool run_case() {
    std::string label = "batch";
    auto p = std::make_unique<int>(7);
    auto job = build<Job>(label, std::move(p));
    if (!job.payload) return false;
    auto link = build<std::pair<int&, int>>(*job.payload, 3);
    link.first += link.second;
    return label == "batch" && job.name == label && !p
        && *job.payload == 10 && &link.first == job.payload.get();
}

int main() { return !run_case(); }
```

**Trace the result**

The first construction copies the name and transfers the pointer, leaving its source empty. The second binds the lvalue `*job.payload` to a reference member of a pair. Adding 3 changes the original resource to 10. The address test rules out a copy.

## II. Real-world case - MSVC STL `<memory>`

[memory · L3670-L3673](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L3670-L3673) (abridged, with internal macros and names from the repository snapshot).

```cpp
_EXPORT_STD template <class _Ty, class... _Types, enable_if_t<!is_array_v<_Ty>, int> = 0>
_NODISCARD_SMART_PTR_ALLOC _CONSTEXPR23 unique_ptr<_Ty> make_unique(_Types&&... _Args) { // make a unique_ptr
    return unique_ptr<_Ty>(new _Ty(_STD forward<_Types>(_Args)...));
}
```

`make_unique` passes the forwarded pack to `new _Ty(...)`. It also takes ownership of the new object through a smart pointer.

## III. Caveats

Check the resource before dereferencing it. The reference member depends on the object owned by `job`. Forwarding neither extends its lifetime nor guarantees repeated consumption of the same rvalue is safe.

## IV. Practice

- 0 - [Accept a forwarding reference pack and restore each argument's category during construction.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/templates/tests/09-perfect-forwarding/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/templates/tests/09-perfect-forwarding/0.cpp`

```bash
d2x checker templates-09-perfect-forwarding-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

Review [single-argument forwarding](../cpp11/20-perfect-forwarding.md) and [C++14 make_unique](../cpp14/08-make-unique.md).

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
