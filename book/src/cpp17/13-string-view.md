<div align=right>

  🌎 [中文] | [English]
</div>

[中文]: ./13-string-view.html
[English]: ../en/cpp17/13-string-view.html

# 借用字符串 - string_view

C++17 提供 `string_view`，解析多行配置时可以只借用键名所在的字符区间。队列要在稍后处理键名，就需要重新考虑谁拥有字符。

| Book | Video | Code | X |
| --- | --- | --- | --- |
| [cppreference](https://en.cppreference.com/w/cpp/string/basic_string_view) / [markdown](https://github.com/mcpp-community/d2mcpp/blob/main/book/src/cpp17/13-string-view.md) | [课程视频](https://space.bilibili.com/65858958/lists/5208246) | [练习代码](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/13-string-view/0.cpp) | [Forum](https://forum.d2learn.org/category/20) |

**为什么需要它？**

把 `const std::string&` 形参改成视图后，调用方可以传字面量或缓冲区的一部分。省去复制的代价是调用方必须维持存储有效。

## 一、基础用法和场景

`find` 找到等号的位置，同时给出了键长。没有等号时返回 `npos`，`substr(0, npos)` 取到末尾。显式构造 `std::string` 留下一个独立副本。

<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <string>
#include <string_view>

std::string_view key(std::string_view line) {
    return line.substr(0, line.find('='));
}

bool run_case() {
    std::string row = "mode=fast";
    auto view = key(row);
    std::string saved(view);
    row.front() = 'M';
    return view == "Mode" && saved == "mode"
        && key("bare") == "bare" && key("=v").empty()
        && key(std::string_view("a\0b=x", 5)).size() == 3;
}

int main() { return !run_case(); }
```

**推演结果**

通过 `front()` 改写一个现有字符，视图读到大写 M，副本仍是小写。显式传长度的最后一行保留中间的零字节。只有指针的构造会提前停止。

## 二、真实案例 - MSVC STL `<__msvc_string_view.hpp>`

[__msvc_string_view.hpp · L1694-L1699](https://github.com/mcpp-community/d2mcpp/blob/main/msvc-stl/stl/inc/__msvc_string_view.hpp#L1694-L1699) （有删节，宏和内部名称沿用仓库快照）。

```cpp
    _NODISCARD constexpr basic_string_view substr(const size_type _Off = 0, size_type _Count = npos) const {
        // return a new basic_string_view moved forward by _Off and trimmed to _Count elements
        _Check_offset(_Off);
        _Count = _Clamp_suffix_size(_Off, _Count);
        return basic_string_view(_Mydata + _Off, _Count);
    }
```

返回表达式组合首地址偏移和长度。原始字符没有被复制。`string::substr` 返回拥有字符的字符串，`string_view::substr` 仍然借用。

## 三、注意事项

若 `s` 是 `string`，写 `string_view v = s.substr(0, 4)` 会借用即将销毁的临时字符串。先写 `std::string_view{s}.substr(0, 4)`，并保持 s 有效。`data()` 也不保证在视图末尾有零字符。

## 进阶实验 · 零拷贝解析端口号

配置行是 `8080,443`，第一列只有四个字节。它后面紧跟逗号，不能把首地址直接交给依赖零结尾的接口。这里约定只接受十进制数字，端口范围为 1 到 65535，允许前导零，不去除空格。

| 输入视图 | 转换结果 | 还要检查什么 |
| --- | --- | --- |
| 前四字节 `8080` | 指针恰好到达视图末尾 | 业务范围 |
| 整行 `8080,443` | 成功转换前缀，指针停在逗号 | 拒绝残留字符 |
| `65536` | 在常见的 32 位 unsigned 上可表示 | 业务上越界 |
| 超长十进制串 | 超过目标类型时 ec 报错 | 不使用失败的结果 |

`from_chars` 操作半开区间。先处理空视图，再计算末尾地址。返回指针和错误码各自提供不同信息。

<!-- exercise: 1 -->
<!-- cpp-check: std=c++17 mode=run -->
```cpp
#include <charconv>
#include <string_view>
#include <optional>
#include <system_error>

std::optional<unsigned> parse_port(std::string_view text) {
    if (text.empty()) return std::nullopt;
    unsigned port = 0;
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, port);
    if (result.ec != std::errc{} || result.ptr != end)
        return std::nullopt;
    if (port == 0 || port > 65535) return std::nullopt;
    return port;
}

bool run_case() {
    std::string_view record = "8080,443";
    return parse_port(record.substr(0, 4)) == 8080
        && parse_port("1") == 1 && parse_port("65535") == 65535
        && !parse_port(record) && !parse_port(" 80")
        && !parse_port("0") && !parse_port("65536")
        && !parse_port("999999999999999999999999999999")
        && !parse_port(std::string_view("8\0x", 3))
        && !parse_port({});
}

int main() { return !run_case(); }
```

**定位漏检**　删去指针比较，整行和包含内嵌零的视图都会误通过。删去范围判断，0 会成为有效端口。对 `"8\0x"` 显式写长度 3 是为了让测试真正包含零字节。

本例返回拥有自身数值的 `optional<unsigned>`，离开输入缓冲区仍可使用。若上层需要区分“语法错误”和“超出允许范围”，可以用[多分支结果](./16-variant.md)保存错误类别。

## 四、练习代码

- 0 - [返回不分配的切片，并在修改之前保存独立副本。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/13-string-view/0.cpp)
- 1 - [只解析视图覆盖的字节，拒绝尾随字符、空输入、数值溢出和越界端口。](https://github.com/mcpp-community/d2mcpp/blob/main/src/cpp17/tests/13-string-view/1.cpp)

[准备环境](../base/chapter_1.md) · `src/cpp17/tests/13-string-view/0.cpp`

```bash
d2x checker cpp17-13-string-view-0
```

### 练习交流讨论

[课程论坛](https://forum.d2learn.org/category/20)

## 特性演进

把视图放入[异步消息](../concurrency/14-mailbox.md)前先确定底层对象能否活到消费结束。

## 五、其他

[阅读路线](../base/reading-map.md) · [d2mcpp](https://github.com/mcpp-community/d2mcpp) · [xlings](https://github.com/openxlings/xlings)
