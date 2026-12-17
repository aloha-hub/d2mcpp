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

## 进阶实验 · 用四次更新击穿两位版本号

版本到底需要多少位？把版本压到两位就能在纸上走完一圈。下标用低三位，A、B、C、D 依次为 1 到 4。读者在第一行保存了头和后继 B，之后暂停。先跟踪不拦截回绕的执行。

| 写者操作 | 栈，从顶到底 | (版本, 头) | 编码 |
| --- | --- | --- | --- |
| 初始 | A B C | (0, A) | 1 |
| 弹出 A | B C | (1, B) | 10 |
| 弹出 B | C | (2, C) | 19 |
| 压入 D | D C | (3, D) | 28 |
| 压回 A | A D C | (0, A) | 1 |

现在读者的 CAS 能成功，却把早已出栈的 B 写回，丢掉了真正的后继 D。第二遍在尚有快照时拒绝从 3 前进到 0。旧读者先尝试 CAS，失败后放弃快照。此时才允许写者重试压入 A，新读者按当前后继 D 弹出 A。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++11 mode=run -->
```cpp
#include <atomic>

unsigned advance(unsigned old, unsigned id) {
    const unsigned tag = ((old >> 3) + 1u) & 3u;
    return (tag << 3) | id;
}

bool replace_head(std::atomic<unsigned>& head, unsigned id, bool snapshots_active) {
    unsigned old = head.load();
    unsigned next = advance(old, id);
    if (snapshots_active && (next >> 3) == 0) return false;
    return head.compare_exchange_strong(old, next);
}

bool replay(bool guard_wrap) {
    const unsigned a = 1, b = 2, c = 3, d = 4;
    std::atomic<unsigned> head{a};
    unsigned expected = head.load();
    const unsigned stale = advance(expected, b);
    if (!replace_head(head, b, guard_wrap) || head.load() != 10 ||
        !replace_head(head, c, guard_wrap) || head.load() != 19 ||
        !replace_head(head, d, guard_wrap) || head.load() != 28)
        return false;
    const bool pushed = replace_head(head, a, guard_wrap);
    const bool accepted = head.compare_exchange_strong(expected, stale);
    if (!guard_wrap) return pushed && accepted && head.load() == 10;

    if (pushed || accepted || expected != 28 || head.load() != 28) return false;
    if (!replace_head(head, a, false) || head.load() != a) return false;
    unsigned fresh = head.load();
    return head.compare_exchange_strong(fresh, advance(fresh, d)) &&
           head.load() == 12;
}

bool run_case() {
    return replay(false) && replay(true);
}

int main() { return !run_case(); }
```

**如何判断复现成功。** 第一遍必须接受错误的更新，第二遍必须拒绝它。若只验证最后头又是 A，就无法区分两条轨迹。检查失败后传回的 28，再确认新读者写入 12，即 (1, D)。

这里用单线程脚本串行安排快照进入和退出，`snapshots_active` 是脚本提供的事实。真正的并发实现若先读一个独立计数器再 CAS，读者可能在两步间进入。需要协调读者注册和回绕，或者证明任一快照存续期间成功更新次数严格小于版本周期。即使阻止了回绕，读取节点仍需独立的寿命保护。

## 四、练习代码

- 0 - [把版本和两位下标打包，失败后解码实际下标并用新版本重试。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/19-aba-reclamation/0.cpp)
- 1 - [让版本按四取模，在仍有快照时拒绝跨过回绕点。](https://github.com/mcpp-community/d2mcpp/blob/main/src/concurrency/tests/19-aba-reclamation/1.cpp)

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
