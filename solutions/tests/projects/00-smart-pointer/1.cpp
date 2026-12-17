// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/00-smart-pointer/1.cpp
// CI and maintainers only. Start with the exercise above.

import std;
import d2x;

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

int main() {
    d2x::check(run_case(), "check object lifetime, weak promotion and block lifetime");
    return 0;
}
