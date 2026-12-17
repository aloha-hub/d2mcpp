// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/00-smart-pointer/1.cpp
// Exercise/练习: projects | 00-smart-pointer | Can a bookmark outlive its document?
// Tips/提示: Separate document and block destruction, copy weak references and acquire ownership only while live.
// Docs/文档: https://en.cppreference.com/w/cpp/memory/weak_ptr/lock
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/00-smart-pointer.md
// Auto-Checker/自动检测命令: d2x checker projects-00-smart-pointer-1

// 1. Separate document and block destruction, copy weak references and acquire ownership only while live.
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
        if (D2X_YOUR_ANSWER) delete this;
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
            D2X_YOUR_ANSWER;
            D2X_YOUR_ANSWER;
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
        if (p) D2X_YOUR_ANSWER;
    }
    Bookmark& operator=(const Bookmark&) = delete;
    ~Bookmark() { if (p) p->drop_weak(); }
    Owner lock() const {
        if (D2X_YOUR_ANSWER) return Owner(nullptr);
        D2X_YOUR_ANSWER;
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
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
