"""Regression tests for the advanced chapters using their marked C++ examples."""
import unittest

if __package__:
    from .test_concurrency import ContractTests
else:
    from test_concurrency import ContractTests


class AdvancedConcurrencyTests(ContractTests):
    def test_stack_preserves_every_item_during_concurrent_push_and_pop(self):
        self.run_contract('17-lock-free-stack', r"""
int main() {
    BatchStack<1024> stack;
    auto worker = [&](int start) {
        std::vector<int> seen;
        for (int i = start; i < start + 256; ++i) {
            if (!stack.try_push(i)) return std::vector<int>{-1};
            int value;
            if (i % 3 && stack.try_pop(value)) seen.push_back(value);
        }
        return seen;
    };
    std::vector<std::future<std::vector<int>>> tasks;
    for (int i = 0; i < 4; ++i)
        tasks.push_back(std::async(std::launch::async, worker, i * 256));
    std::vector<int> items;
    for (auto& task : tasks) {
        auto local = task.get();
        items.insert(items.end(), local.begin(), local.end());
    }
    int value;
    while (stack.try_pop(value)) items.push_back(value);
    if (items.size() != 1024 || stack.try_push(42)) return 1;
    std::sort(items.begin(), items.end());
    for (int i = 0; i < 1024; ++i) if (items[i] != i) return 2;
    return 0;
}
""")

    def test_queue_preserves_each_producers_order(self):
        self.run_contract('18-lock-free-queue', r"""
int main() {
    BatchQueue queue;
    std::vector<std::future<void>> writers;
    for (int id = 0; id < 4; ++id)
        writers.push_back(std::async(std::launch::async, [&, id] {
            for (int i = 0; i < 500; ++i) queue.push(4 * i + id);
        }));
    for (auto& writer : writers) writer.get();
    int next[4] = {0, 1, 2, 3};
    for (int i = 0; i < 2000; ++i) {
        int value;
        if (!queue.try_pop(value) || value < 0 || value >= 2000) return 1;
        if (value != next[value % 4]) return 2;
        next[value % 4] += 4;
    }
    int value;
    return queue.try_pop(value);
}
""")

    def test_hazard_protects_every_read_until_scope_exit(self):
        self.run_contract('20-hazard-pointers', r"""
int main() {
    Snapshot data(0);
    auto writer = std::async(std::launch::async, [&] {
        std::size_t freed = 0;
        for (int i = 1; i <= 1000; ++i) {
            data.replace(i);
            freed += data.scan();
        }
        return freed;
    });
    int previous = 0;
    for (int i = 0; i < 1000; ++i) {
        Snapshot::Guard g(data);
        int first = g.read();
        if (first < previous || first > 1000 || first != g.read()) return 1;
        previous = first;
    }
    auto freed = writer.get();
    if (freed + data.scan() != 1000 || data.scan() != 0) return 2;
    Snapshot::Guard latest(data);
    return latest.read() != 1000;
}
""")


if __name__ == '__main__':
    unittest.main()
