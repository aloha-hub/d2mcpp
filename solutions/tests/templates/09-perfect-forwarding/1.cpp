// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/templates/tests/09-perfect-forwarding/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

using Handle = std::unique_ptr<int>;

struct Packet {
    Handle data;
    Handle& payload() & { return data; }
    const Handle& payload() const & { return data; }
    Handle payload() && { return std::move(data); }
    Handle payload() const && = delete;
};

template<class P>
decltype(auto) unpack(P&& packet) {
    return std::forward<P>(packet).payload();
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
    return 0;
}
