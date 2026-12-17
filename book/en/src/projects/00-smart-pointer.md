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

## Advanced lab · Can a bookmark outlive its document?

A bookmark may stay in the address bar after a document closes. An editor that already acquired the document should be able to finish. A later click on the same bookmark must yield an empty handle. Keep the single-threaded model and put the document in an `optional` so its lifetime can end while the block is still allocated.

### Trace both counts

`strong` counts handles that own the document. Each nonempty bookmark holds one weak reference. All owners together hold one more, retained until document destruction finishes. Even if a document releases a bookmark during destruction, the block survives that call.

| After the operation | strong | weak | Document |
|---|---:|---:|---|
| Create the window | 1 | 1 | Page 1 |
| Create a and copy it into b | 1 | 3 | Page 1 |
| Lock b for editing and close the window | 1 | 3 | Page 1 |
| Change the page and lock a for reading | 2 | 3 | Page 8 |
| Leave the inner scope | 0 | 1 | Destroyed |
| Destroy a | — | — | Block freed |

This example keeps only move construction and `lock()` for acquiring an existing document. The private constructor adopts a reference that has already been counted, so a successful lock increments exactly once. Predict the order of destruction from the table.

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <cstddef>
#include <optional>
#include <utility>

struct Counts { int objects = 0, blocks = 0; };

struct Document {
    Counts& log;
    int page = 1;
    explicit Document(Counts& c) : log(c) {}
    ~Document() { ++log.objects; }
};

struct Block {
    std::size_t strong = 1, weak = 1;  // one implicit weak reference
    Counts& log;
    std::optional<Document> doc;
    explicit Block(Counts& c) : log(c), doc(std::in_place, c) {}
    ~Block() { ++log.blocks; }
    void drop_weak() {
        if (--weak == 0) delete this;
    }
};

class Owner {
    friend class Bookmark;
    Block* p;
    explicit Owner(Block* b) : p(b) {}  // adopt an already counted reference
public:
    explicit Owner(Counts& log) : p(new Block(log)) {}
    Owner(const Owner&) = delete;
    Owner& operator=(const Owner&) = delete;
    Owner(Owner&& rhs) noexcept : p(std::exchange(rhs.p, nullptr)) {}
    ~Owner() { reset(); }
    void reset() {
        auto b = std::exchange(p, nullptr);
        if (b && --b->strong == 0) {
            b->doc.reset();
            b->drop_weak();
        }
    }
    Document* get() const { return p ? &*p->doc : nullptr; }
};

class Bookmark {
    Block* p;
public:
    explicit Bookmark(const Owner& owner) : p(owner.p) {
        if (p) ++p->weak;
    }
    Bookmark(const Bookmark& rhs) : p(rhs.p) {
        if (p) ++p->weak;
    }
    Bookmark& operator=(const Bookmark&) = delete;
    ~Bookmark() { if (p) p->drop_weak(); }
    Owner lock() const {
        if (!p || p->strong == 0) return Owner(nullptr);
        ++p->strong;
        return Owner(p);
    }
};

bool run_case() {
    Counts c;
    {
        Owner window(c);
        Bookmark a(window);
        {
            Bookmark b(a);
            auto editing = b.lock();
            if (!editing.get() || editing.get() != window.get()) return false;
            window.reset();
            Bookmark empty(window);
            if (empty.lock().get() || c.objects != 0) return false;
            editing.get()->page = 8;
            auto reading = a.lock();
            if (!reading.get() || reading.get()->page != 8) return false;
        }
        if (c.objects != 1 || c.blocks != 0 || a.lock().get()) return false;
    }
    if (c.blocks != 1) return false;
    Owner alone(c);  // no bookmarks
    alone.reset();
    return c.objects == 2 && c.blocks == 2;
}

int main() { return !run_case(); }
```

**Use two probes to identify the bug.** The inner scope releases `reading` first, then the last strong reference in `editing` and finally `b`. Delaying document destruction until block deletion would leave `objects` at zero here. Forgetting the implicit weak release would leave `blocks` at zero after the last bookmark disappears. The second document has no bookmarks and exercises both releases in one `reset()`.

Here `delete this` relies on a block allocated with `new`. No member may be accessed after deletion. Concurrent code also needs an atomic increment conditional on a nonzero count. Even two separate atomic operations leave room for the last owner to exit between them.

## IV. Practice

- 0 - [Implement copy counting, move transfer, assignment by swap and final release.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/00-smart-pointer/0.cpp)
- 1 - [Separate document and block destruction, copy weak references and acquire ownership only while live.](https://github.com/mcpp-community/d2mcpp/blob/main/src/en/projects/tests/00-smart-pointer/1.cpp)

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
