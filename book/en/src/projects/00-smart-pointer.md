<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ../../projects/00-smart-pointer.html
[English]: ./00-smart-pointer.html

# Build a smart pointer with shared ownership and RAII

Start with the [C++11 smart pointer interface](../cpp11/27-smart-pointers.md) and build a single-threaded `Shared<T>` in C++17. Allocate the object and strong count together. The final owner frees the block.

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/memory/shared_ptr) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/00-smart-pointer.md) | [Playlist](https://space.bilibili.com/65858958/lists/5208246) | [Practice](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/00-smart-pointer/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**What problem does this solve?**

Two windows edit one noncopyable document. Closing either window must leave the other usable. Copying the address and deleting it from both destructors would release the document twice.

## I. Basic usage and scenarios

**Write the invariant first.** Every live, nonempty handle contributes one to its block. Copy adds an owner. Move transfers the existing contribution and clears its source. An empty handle reports a null pointer and a count of zero.

**Implement assignment.** Construct a by-value parameter, swap handles and let the parameter release the old block. Sketch the count during `a = alias`. Would self-assignment ever destroy the last owner's object early?

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <memory>
#include <utility>

template<class T>
class Shared {
    struct Block {
        std::size_t owners = 1;
        T object;

        template<class... A>
        explicit Block(A&&... args) : object(std::forward<A>(args)...) {}
    };
    Block* block = nullptr;
    explicit Shared(Block* p) noexcept : block(p) {}
public:
    Shared() = default;

    template<class... A>
    static Shared make(A&&... args) {
        return Shared(new Block(std::forward<A>(args)...));
    }
    Shared(const Shared& other) noexcept : block(other.block) {
        if (block) ++block->owners;
    }
    Shared(Shared&& other) noexcept
        : block(std::exchange(other.block, nullptr)) {}

    Shared& operator=(Shared other) noexcept {
        std::swap(block, other.block);
        return *this;
    }
    ~Shared() {
        if (block && --block->owners == 0) delete block;
    }
    void reset() noexcept { *this = Shared{}; }
    std::size_t use_count() const noexcept { return block ? block->owners : 0; }
    T* get() const noexcept { return block ? std::addressof(block->object) : nullptr; }
    T& operator*() const noexcept { return *get(); }
    T* operator->() const noexcept { return get(); }
};

struct Probe {
    int& destroyed;
    int value = 0;
    explicit Probe(int& counter) : destroyed(counter) {}
    Probe(const Probe&) = delete;
    ~Probe() { ++destroyed; }
};

bool run_case() {
    int destroyed = 0;
    {
        auto a = Shared<Probe>::make(destroyed);
        auto b = a;
        auto c = std::move(b);
        if (b.get() || b.use_count() || a.use_count() != 2) return false;
        c->value = 9;
        auto& alias = a;
        a = alias;
        if (a.get() != c.get() || (*a).value != 9 || c.use_count() != 2) return false;
        auto d = Shared<Probe>::make(destroyed);
        d = a;
        if (destroyed != 1 || a.use_count() != 3) return false;
        d.reset();
        b = std::move(c);
        a.reset();
        if (c.get() || b.use_count() != 1 || destroyed != 1) return false;
    }
    return destroyed == 2;
}

int main() { return !run_case(); }
```

**Trace the result**

`a` and `c` share the first object. Self-assignment takes the count from 2 to 3 and back to 2. Assigning to `d` destroys the second object. Resetting `d` and `a` leaves only `b`. Its scope exit records the second destruction.

## II. Real-world case - MSVC STL `<memory>`

[memory · L1173-L1186](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L1173-L1186) (abridged, with internal macros and names from the repository snapshot).

```cpp
    void _Incref() noexcept { // increment use count
        _MT_INCR(_Uses);
    }

    void _Incwref() noexcept { // increment weak reference count
        _MT_INCR(_Weaks);
    }

    void _Decref() noexcept { // decrement use count
        if (_MT_DECR(_Uses) == 0) {
            _Destroy();
            _Decwref();
        }
    }
```

`_Destroy` ends the object's lifetime. The library still needs `_Decwref` to handle weak references. Our block has no weak references, so one `delete` handles both lifetimes.

## III. Caveats

If object construction throws, `new Block(...)` releases the allocation. Dereferencing an empty handle is invalid. The counter assumes no overflow and provides no synchronization. Cycles can leak. Prefer `std::make_shared` in applications and consider `std::weak_ptr` for back references.

## IV. Practice

- 0 - [Implement copy counting, move transfer, assignment by swap and final release.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/00-smart-pointer/0.cpp)

[Setup](../base/chapter_1.md) · `src/en/projects/tests/00-smart-pointer/0.cpp`

```bash
d2x checker projects-00-smart-pointer-0
```

### Exercise discussion

[Course forum](https://forum.d2learn.org/category/20)

## Feature evolution

C++14 introduced `std::exchange` to read and replace a value in one expression. Extend `Probe` with a throwing constructor and check that a failed factory call causes no extra destruction.

## V. Additional resources

[Reading paths](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
