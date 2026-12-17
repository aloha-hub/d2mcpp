// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/templates/tests/09-perfect-forwarding/1.cpp
// Exercise/练习: templates | 09-perfect-forwarding | 转发对象并保留访问器的返回类型
// Tips/提示: 按值类别选择 payload 重载，左值借用句柄，右值移交所有权。
// Docs/文档: https://en.cppreference.com/w/cpp/utility/forward
// https://github.com/mcpp-community/d2mcpp/blob/main/book/src/templates/09-perfect-forwarding.md
// Auto-Checker/自动检测命令: d2x checker templates-09-perfect-forwarding-1

// 1. 按值类别选择 payload 重载，左值借用句柄，右值移交所有权。
import std;
import d2x;

using Handle = std::unique_ptr<int>;

struct Packet {
    Handle data;
    Handle& payload() & { return data; }
    const Handle& payload() const & { return data; }
    Handle payload() && { return D2X_YOUR_ANSWER; }
    Handle payload() const && = delete;
};

template<class P>
D2X_YOUR_ANSWER unpack(P&& packet) {
    return D2X_YOUR_ANSWER.payload();
}

bool run_case() {
    Packet p{std::make_unique<int>(6)};
    const Packet& view = p;
    static_assert(std::is_same<decltype(unpack(p)), Handle&>::value, "borrow");
    static_assert(std::is_same<decltype(unpack(view)), const Handle&>::value,
                  "const handle");
    static_assert(std::is_same<decltype(unpack(std::move(p))), Handle>::value,
                  "take ownership");
    if (&unpack(p) != &p.data || !unpack(view)) return false;
    *unpack(p) = 9;
    auto owned = unpack(std::move(p));
    auto empty = unpack(Packet{});
    return !p.data && owned && *owned == 9 && !empty;
}

int main() {
    d2x::check(run_case(), "payload borrowing or ownership mismatch");
    d2x::wait(); // 2. 通过检查后删除本行。
    return 0;
}
