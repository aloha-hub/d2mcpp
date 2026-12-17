// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// file: src/en/projects/tests/05-async-logger/1.cpp
// Exercise/练习: projects | 05-async-logger | Implement flush with a queue marker
// Tips/提示: Give each marker its own future and acknowledge it in FIFO order with success or the first write exception.
// Docs/文档: https://en.cppreference.com/w/cpp/thread/promise/set_exception
// https://github.com/mcpp-community/d2mcpp/blob/main/book/en/src/projects/05-async-logger.md
// Auto-Checker/自动检测命令: d2x checker projects-05-async-logger-1

// 1. Give each marker its own future and acknowledge it in FIFO order with success or the first write exception.
import std;
import d2x;

struct WriteError {};
class Stream {
    using Marker = std::promise<void>;
    using Item = std::variant<std::string, Marker>;
    std::queue<Item> items;
    std::exception_ptr failure;
public:
    void log(std::string s) { items.emplace(std::move(s)); }

    std::future<void> flush() {
        Marker ack;
        auto result = D2X_YOUR_ANSWER;
        items.emplace(D2X_YOUR_ANSWER);
        return result;
    }

    template<class Sink>
    bool step(Sink& write) {  // process one item in FIFO order
        if (items.empty()) return false;
        auto item = std::move(items.front());
        items.pop();
        if (auto ack = std::get_if<Marker>(&item)) {
            if (failure) ack->set_exception(D2X_YOUR_ANSWER);
            else D2X_YOUR_ANSWER;
        } else if (!failure) {
            try { write(std::get<std::string>(item)); }
            catch (...) { failure = D2X_YOUR_ANSWER; }
        }
        return true;
    }
};

bool run_case() {
    auto ready = [](std::future<void>& f) {
        return f.wait_for(std::chrono::seconds{0}) == std::future_status::ready;
    };
    std::string output;
    auto write = [&](const std::string& line) {
        if (line == "B") throw WriteError{};
        output += line;
    };
    Stream stream;
    auto empty = stream.flush();
    stream.log("A");
    auto first = stream.flush();
    stream.log("B");
    auto second = stream.flush();
    stream.log("C");
    auto third = stream.flush();

    if (!stream.step(write) || !ready(empty) || !output.empty()) return false;
    empty.get();
    if (!stream.step(write) || output != "A" || ready(first)) return false;
    if (!stream.step(write) || !ready(first) || ready(second)) return false;
    while (stream.step(write)) {}
    first.get();  // B failed later
    auto failed = [&](std::future<void>& f) {
        if (!ready(f)) return false;
        try { f.get(); }
        catch (const WriteError&) { return true; }
        return false;
    };
    return failed(second) && failed(third) && output == "A";
}

int main() {
    d2x::check(run_case(), "each marker must report the outcome of its own FIFO prefix");
    d2x::wait(); // 2. Remove after verifying all checks.
    return 0;
}
