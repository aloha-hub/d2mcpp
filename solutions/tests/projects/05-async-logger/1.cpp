// d2mcpp: https://github.com/mcpp-community/d2mcpp
// license: Apache-2.0
// reference solution for: src/projects/tests/05-async-logger/1.cpp
// CI and maintainers only. Start with the exercise above.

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
        auto result = ack.get_future();
        items.emplace(std::move(ack));
        return result;
    }

    template<class Sink>
    bool step(Sink& write) {  // process one item in FIFO order
        if (items.empty()) return false;
        auto item = std::move(items.front());
        items.pop();
        if (auto ack = std::get_if<Marker>(&item)) {
            if (failure) ack->set_exception(failure);
            else ack->set_value();
        } else if (!failure) {
            try { write(std::get<std::string>(item)); }
            catch (...) { failure = std::current_exception(); }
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
    return 0;
}
