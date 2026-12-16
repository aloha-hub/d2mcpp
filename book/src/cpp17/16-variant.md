<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./16-variant.html
[English]: ../en/cpp17/16-variant.html

# 有类型的消息 - variant 与 visit

计数器接收“增加”和“清零”两种消息。C++17 的 `variant` 让每种命令只携带自己需要的字段，`visit` 根据当前分支选择处理函数。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/utility/variant) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/16-variant.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/16-variant/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

若使用枚举加整数，清零时那个整数代表什么？把清零建模为空类型就消除了无效参数。命令集合封闭时，新增分支还能迫使访问者补全处理逻辑。

## 一、基础用法和场景

把状态引用放在访问者里，把数据放在消息里。每个重载接收一种命令。`holds_alternative` 用于只问类型，`get_if` 在类型不匹配时返回空指针。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <variant>

struct Add { int amount; };
struct Clear {};
using Command = std::variant<Add, Clear>;

struct Execute {
    int& total;
    void operator()(Add a) const { total += a.amount; }
    void operator()(Clear) const { total = 0; }
};

bool run_case() {
    int total = 4;
    Command cmd = Add{3};
    std::visit(Execute{total}, cmd);
    if (total != 7 || !std::holds_alternative<Add>(cmd)) return false;
    cmd = Clear{};
    std::visit(Execute{total}, cmd);
    return total == 0 && std::get_if<Add>(&cmd) == nullptr;
}

int main() { return !run_case(); }
```

**推演结果**

从 4 开始，加 3 得 7。赋值为 `Clear{}` 替换了活动分支。第二次访问后为 0，再取 `Add` 不会读到先前的 3。试加一个 `Pause` 类型而不加重载，观察实例化错误。

## 二、真实案例 - MSVC STL `<variant>`

[variant · L1154-L1159](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/variant#L1154-L1159) （有删节，宏和内部名称沿用仓库快照）。

```cpp
_EXPORT_STD template <class _Ty, class... _Types>
_NODISCARD constexpr bool holds_alternative(const variant<_Types...>& _Var) noexcept {
    // true iff _Var holds alternative _Ty
    constexpr size_t _Idx = _Meta_find_unique_index<variant<_Types...>, _Ty>::value;
    if constexpr (_Idx != _Meta_npos) {
        return _Var.index() == _Idx;
```

按类型查询先确定唯一的下标，再与运行期的 `index()` 比较。同一类型出现两次就无法按类型唯一定位，可用带业务意义的包装类型。

## 三、注意事项

访问者要覆盖所有可能组合，C++17 下各分支返回类型和值类别要一致。某些抛异常的类型切换会留下 `valueless_by_exception`，这时访问会抛 `bad_variant_access`。共享同一消息对象仍需同步。

## 四、练习代码

- 0 - [使用访问者分发命令并验证当前分支。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/16-variant/0.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp17/tests/16-variant/0.cpp`

```bash
d2x checker cpp17-16-variant-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

对照 [optional](./12-optional-init.md) 的单一缺失状态，再把消息送入[单消费者信箱](../concurrency/14-mailbox.md)。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
