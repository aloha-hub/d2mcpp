<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./00-smart-pointer.html
[English]: ../en/projects/00-smart-pointer.html

# 手写智能指针 - 共享所有权与 RAII

沿着 [C++11 智能指针](../cpp11/27-smart-pointers.md)的接口，用 C++17 写一个单线程 `Shared<T>`。一个控制块里放对象和强引用计数，工厂一次分配，最后一位所有者析构时释放。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/memory/shared_ptr) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/projects/00-smart-pointer.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/00-smart-pointer/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

两个窗口指向同一份不可复制的文档。关闭任一窗口，另一个还应能修改文档。若逐位复制裸指针并在每次析构时 `delete`，第二次释放就会出错。

## 一、基础用法和场景

**先写不变量。** 每个非空句柄恰好贡献一次计数。复制增加一票，移动交出已有的一票，源句柄归空。空句柄的 `get()` 返回空指针，计数为零。

**再处理赋值。** 参数按值接收，先构造新句柄，交换后由参数的析构函数释放旧资源。画出 `a = alias` 时控制块上的计数变化，检查最后一位所有者自赋值会不会提前销毁对象。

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

**推演结果**

`a` 和 `c` 共享第一份对象。自赋值时计数从 2 到 3 再回到 2。`d = a` 释放第二份对象，第一次记录销毁。重置 `d` 和 `a` 后只剩 `b`。离开作用域才记录第二次销毁。

## 二、真实案例 - MSVC STL `<memory>`

[memory · L1173-L1186](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/memory#L1173-L1186) （有删节，宏和内部名称沿用仓库快照）。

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

`_Destroy` 结束对象生命，`_Decwref` 还要处理弱引用。我们的控制块没有弱引用，释放对象与释放控制块合并在一次 `delete` 里。

## 三、注意事项

`new Block(...)` 在对象构造抛出时会释放本次分配。禁止解引用空句柄。计数假设不会溢出，无并发同步，也无法打破环。工程代码优先使用 `std::make_shared`，遇到回指关系考虑 `std::weak_ptr`。

## 进阶实验 · 窗口关了，书签还能用吗？

地址栏里的书签可以比文档活得久。关闭最后一个窗口时，编辑中的临时句柄仍应保住文档。等编辑也结束，点击旧书签必须得到空句柄。沿用上面的单线程模型，先把对象改存于 `optional` 中，这样可以在不释放控制块的情况下单独析构它。

### 追踪两种计数

`strong` 统计拥有文档的句柄。每个非空书签贡献一个弱引用，所有强引用合计再占一个隐含的弱引用。这一份保留到文档析构完成，哪怕文档本身在析构时释放了一个书签，控制块也仍然有效。

| 操作完成后 | strong | weak | 文档 |
|---|---:|---:|---|
| 创建窗口 | 1 | 1 | 第 1 页 |
| 创建 a 并复制为 b | 1 | 3 | 第 1 页 |
| b 提升为 editing，随后关闭窗口 | 1 | 3 | 第 1 页 |
| 改页后 a 提升为 reading | 2 | 3 | 第 8 页 |
| 内层作用域结束 | 0 | 1 | 已析构 |
| a 析构 | — | — | 控制块已释放 |

本例只保留移动构造和 `lock()` 两条取得已有文档的路径。私有构造函数接管已经计数的指针，因此提升成功时只加一次。先用表格预测每个析构函数的执行次序。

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

**用两个独立的观测点定位错误。** 内层先销毁 `reading`，再释放 `editing` 的最后一份强引用，最后销毁 `b`。如果一直等到控制块析构才销毁文档，此时 `objects` 仍为 0。若忘了减去隐含的弱引用，最后一个书签消失后 `blocks` 仍为 0。没有书签的第二份文档还检查两次释放能否在同一次 `reset()` 中完成。

`delete this` 只适用于这里由 `new` 创建的控制块，调用后不能再访问其成员。并发版本还需要让“计数非零才递增”成为一个原子操作。两个独立的原子读写仍可能在中间遇到最后一位所有者退出。

## 四、练习代码

- 0 - [补全复制计数、移动清空、赋值交换和最后一次释放。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/00-smart-pointer/0.cpp)
- 1 - [分开释放文档与控制块，补全弱引用复制和有条件的提升。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/00-smart-pointer/1.cpp)

[准备环境](../base/chapter_1.md) · `src/projects/tests/00-smart-pointer/0.cpp`

```bash
d2x checker projects-00-smart-pointer-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++14 的 `std::exchange` 让移动构造可以在一个表达式里取旧值并写空。扩展题是把 `Probe` 的构造改成可抛异常，验证工厂失败时没有额外的析构调用。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
