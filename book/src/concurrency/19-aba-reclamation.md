<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./19-aba-reclamation.html
[English]: ../en/concurrency/19-aba-reclamation.html

# 重现 ABA 与版本标记 - ABA and reclamation

用 C++11 原子整数和 future 固定原书第 7 章中一种棘手的交错。节点用稳定的数组下标表示，即使故意让一次错误的 CAS 成功也没有悬空指针。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/atomic/atomic/compare_exchange) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/concurrency/19-aba-reclamation.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/19-aba-reclamation/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

初始链为 A → B → C。一个读者打算弹出 A，缓存了后继 B。其他线程先取出 A 和 B，再将 A 放回。现在链是 A → C。只比较 A 会让已取出的 B 重新出现。

## 一、基础用法和场景

| 时刻 | 不带版本的头 | 带版本的头 |
| --- | --- | --- |
| 读者拍快照 | A | (0, A) |
| 取出 A | B | (1, B) |
| 取出 B | C | (2, C) |
| 放回 A | A | (3, A) |
| 尝试按旧快照弹出 | 误写 B | 拒绝，返回 (3, A) |

低两位编码空、A、B、C，高位是版本。两个模型独立比较。用 `get()` 等变更结束，主线程前后读取 `next` 的时机明确，不需要靠延时碰运气。

<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>
#include <future>

unsigned packed(unsigned generation, unsigned id) {
    return (generation << 2) | id;
}

bool run_case() {
    const unsigned a = 1, b = 2, c = 3;
    unsigned next[] = {0, b, c, 0};
    std::atomic<unsigned> plain{a}, tagged{packed(0, a)};
    unsigned old = plain.load();
    unsigned snapshot = tagged.load();
    const unsigned stale = next[old];

    auto change = std::async(std::launch::async, [&] {
        plain.store(b);
        tagged.store(packed(1, b));
        plain.store(c);
        tagged.store(packed(2, c));
        next[a] = c;
        plain.store(a);
        tagged.store(packed(3, a));
    });
    change.get();

    const bool accepted = plain.compare_exchange_strong(old, stale);
    const bool rejected = !tagged.compare_exchange_strong(
        snapshot, packed(1, stale));
    if (!accepted || plain.load() != b || !rejected
        || snapshot != packed(3, a)) return false;
    const unsigned current = snapshot & 3u;
    const unsigned generation = snapshot >> 2;
    const unsigned desired = packed(generation + 1, next[current]);
    return tagged.compare_exchange_strong(snapshot, desired)
        && tagged.load() == packed(4, c);
}

int main() { return !run_case(); }
```

**推演结果**

普通 CAS 把 B 写回，程序把这个错误当作预期观察。带版本的 CAS 会把当前值写回 `snapshot`。重新解码头节点、读取它现在的后继 C，再把版本推进到 4，才完成有效弹出。

## 二、真实案例 - MSVC STL `<atomic>`

[atomic · L744-L751](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/atomic#L744-L751) （有删节，宏和内部名称沿用仓库快照）。

```cpp
        _ATOMIC_CHOOSE_INTRINSIC(static_cast<unsigned int>(_Order), _Prev_bytes, _InterlockedCompareExchange8,
            _STD _Atomic_address_as<char>(_Storage), _STD _Bit_cast<char>(_Desired), _Expected_bytes);
        if (_Prev_bytes == _Expected_bytes) {
            return true;
        }

        reinterpret_cast<char&>(_Expected) = _Prev_bytes;
        return false;
```

这个分支只比较预期值和当前位模式。即使采用默认顺序一致序，硬件也不会替算法记住两次相等之间发生的修改。这里的内部宏负责具体平台上的原子操作。

## 三、注意事项

有限位宽的版本会回绕，必须约束快照存活期间的更新次数。头和版本需要一起原子比较。版本无法让已释放的对象复活，读取后继之前仍要保证节点存活。反过来，即使对象始终存活，重新插入同一节点也会带来逻辑 ABA。

## 四、练习代码

- 0 - [把版本和两位下标打包，失败后解码实际下标并用新版本重试。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/19-aba-reclamation/0.cpp)

[准备环境](../base/chapter_1.md) · `src/concurrency/tests/19-aba-reclamation/0.cpp`

```bash
d2x checker concurrency-19-aba-reclamation-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

C++11 的 CAS 足以重现实验。比较[整批回收](./17-lock-free-stack.md)和[危险指针](./20-hazard-pointers.md)各自覆盖的生命周期问题。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
