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

## 四、练习代码

- 0 - [补全复制计数、移动清空、赋值交换和最后一次释放。](https://github.com/mcpp-community/d2mcpp/blob/main/src/projects/tests/00-smart-pointer/0.cpp)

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
