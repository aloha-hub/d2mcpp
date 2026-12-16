"""Exercise concurrency contracts using the actual documented implementations."""
import importlib.util
import os
from pathlib import Path
import re
import shlex
import shutil
import sys
import unittest

SPEC = importlib.util.spec_from_file_location('concurrency_examples', Path(__file__).with_name('doc-examples.py'))
checker = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = checker
SPEC.loader.exec_module(checker)
ROOT = Path(__file__).resolve().parents[2]


def examples(language='zh', module='concurrency'):
    base = ROOT / ('book/src' if language == 'zh' else 'book/en/src') / module
    return {p.stem: checker.parse_document(p) for p in sorted(base.glob('*.md'))}


class SourceParityTests(unittest.TestCase):
    def test_bilingual_examples_and_reference_answers_share_the_implementation(self):
        for module in ('concurrency', 'templates', 'projects'):
            with self.subTest(module=module):
                self.check_module(module)

    def check_module(self, module):
        chinese, english = examples('zh', module), examples('en', module)
        topics = {p.name for p in (ROOT / 'solutions/tests' / module).iterdir() if p.is_dir()}
        self.assertEqual(set(chinese), topics)
        self.assertTrue(topics)
        self.assertEqual(sorted(int(name.split('-')[0]) for name in topics), list(range(len(topics))))
        self.assertEqual(chinese.keys(), english.keys())
        for slug, marked in chinese.items():
            with self.subTest(topic=slug):
                self.assertTrue(marked)
                self.assertIn('int main() { return !run_case(); }', marked[0].code)
                self.assertEqual([(e.options, e.code) for e in marked],
                                 [(e.options, e.code) for e in english[slug]])
                article = re.sub(r'^#include[^\n]*\n', '', marked[0].code, flags=re.M)
                article = article.split('int main() { return !run_case(); }')[0].strip()
                answer = (ROOT / f'solutions/tests/{module}/{slug}/0.cpp').read_text(encoding='utf-8')
                answer = answer.split('import d2x;')[1].split('int main() {')[0].strip()
                self.assertEqual(article, answer)
                bodies = []
                for prefix in ('src', 'src/en'):
                    exercise = (ROOT / f'{prefix}/{module}/tests/{slug}/0.cpp').read_text(encoding='utf-8')
                    self.assertIn('D2X_YOUR_ANSWER', exercise)
                    self.assertIn('d2x::wait();', exercise)
                    bodies.append(exercise.split('import d2x;')[1].split('int main() {')[0].strip())
                self.assertEqual(*bodies)


class ContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.compiler = shlex.split(os.environ.get('CXX', ''))
        if not cls.compiler:
            cls.compiler = [next((p for name in ('clang++', 'g++', 'c++') if (p := shutil.which(name))), '')]
        if not cls.compiler[0]:
            raise RuntimeError('C++ compiler required for concurrency regressions')
        checker.bootstrap(cls.compiler)

    def run_contract(self, slug, harness):
        original = examples()[slug][0]
        marker = 'int main() { return !run_case(); }'
        self.assertIn(marker, original.code)
        code = original.code.replace(marker, harness)
        example = checker.Example(original.doc, original.line, {'mode': 'run'}, code)
        for standard in (original.options['std'], 'c++23'):
            with self.subTest(standard=standard):
                result = checker.check(example, standard, 'pass', self.compiler)
                self.assertTrue(result['passed'], result.get('error'))


class BehaviorTests(ContractTests):
    def test_reservations_conserve_capacity(self):
        self.run_contract('13-cas-budget', r"""
#include <vector>
int main() {
    std::atomic<int> left{101};
    std::vector<std::future<int>> workers;
    for (int i = 0; i < 4; ++i)
        workers.push_back(std::async(std::launch::async, [&] {
            int count = 0;
            while (reserve(left, 3)) ++count;
            return count;
        }));
    int total = 0;
    for (auto& worker : workers) total += worker.get();
    return total != 33 || left.load() != 2 || reserve(left, -1);
}
""")

    def test_mailbox_drains_and_rejects_after_stop(self):
        self.run_contract('14-mailbox', r"""
int main() {
    Mailbox box;
    for (int i = 0; i < 20; ++i) box.send(Credit{2});
    box.send(Debit{41});
    box.send(Debit{4});
    box.send(Stop{});
    auto result = std::async(std::launch::async, [&] { return process(box); });
    return result.get() != 36 || box.send(Stop{}) || box.send(Credit{1});
}
""")

    def test_stop_releases_multiple_waiters(self):
        self.run_contract('15-cooperative-stop', r"""
int main() {
    StopGate gate;
    auto a = std::async(std::launch::async, [&] { return gate.wait(); });
    std::future<bool> b;
    try { b = std::async(std::launch::async, [&] { return gate.wait(); }); }
    catch (...) { gate.request(); throw; }
    gate.request();
    return !(a.get() && b.get() && gate.wait());
}
""")

    def test_early_notification_and_concurrent_wait(self):
        self.run_contract('03-synchronization', r'''
int main() {
    OneShot event;
    auto waiter = std::async(std::launch::async, [&] {
        return event.wait_until(std::chrono::steady_clock::time_point::max());
    });
    event.signal(); // works whether the waiter has started or not
    return !waiter.get();
}
''')

    def test_close_releases_both_producer_and_consumer_waits(self):
        self.run_contract('05-lock-based-queue', r'''
#include <future>
int main() {
    BoundedQueue full(1), empty(1);
    full.push(1);
    std::promise<void> pushing, popping;
    auto push_started = pushing.get_future();
    auto pop_started = popping.get_future();
    auto writer = std::async(std::launch::async, [&] { pushing.set_value(); return full.push(2); });
    auto reader = std::async(std::launch::async, [&] { popping.set_value(); return empty.pop(); });
    push_started.wait();
    pop_started.wait();
    full.close();
    empty.close();
    return writer.get() || reader.get().has_value() || full.pop() != 1 || full.pop().has_value();
}
''')

    def test_queue_multiple_producers_and_consumers_deliver_each_item_once(self):
        self.run_contract('05-lock-based-queue', r'''
#include <vector>
#include <algorithm>
int main() {
    BoundedQueue queue(3);
    std::mutex output_mutex;
    std::vector<int> received;
    received.reserve(600);
    std::vector<std::thread> consumers, producers;
    struct Cleanup {
        BoundedQueue& queue;
        std::vector<std::thread>& producers;
        std::vector<std::thread>& consumers;
        ~Cleanup() {
            for (auto& t : producers) if (t.joinable()) t.join();
            queue.close();
            for (auto& t : consumers) if (t.joinable()) t.join();
        }
    };
    {
        Cleanup cleanup{queue, producers, consumers};
        for (int i = 0; i < 3; ++i) consumers.emplace_back([&] {
            while (auto item = queue.pop()) {
                std::lock_guard<std::mutex> lock(output_mutex);
                received.push_back(*item);
            }
        });
        for (int i = 0; i < 3; ++i) producers.emplace_back([&, i] {
            for (int n = 0; n < 200; ++n) queue.push(i * 200 + n);
        });
    }
    std::sort(received.begin(), received.end());
    if (received.size() != 600) return 1;
    for (int i = 0; i < 600; ++i) if (received[i] != i) return 2;
    return 0;
}
''')

    def test_pool_drains_pending_tasks_and_survives_task_exceptions(self):
        self.run_contract('08-thread-pool', r'''
int main() {
    std::promise<void> entered, release;
    auto started = entered.get_future();
    auto gate = release.get_future().share();
    std::vector<std::future<int>> pending;
    std::future<int> failed;
    {
        ThreadPool pool(1);
        // Always release the first worker if later allocation/submission throws.
        struct Release { std::promise<void>& signal; ~Release() { signal.set_value(); } } unblock{release};
        auto blocked = pool.submit([&] { entered.set_value(); gate.wait(); return -1; });
        started.wait();
        failed = pool.submit([]() -> int { throw std::runtime_error("expected"); });
        for (int i = 0; i < 100; ++i) pending.push_back(pool.submit([i] { return i; }));
        pool.close();
        pool.close();
    } // unblock before pool destruction; pool must drain everything
    bool delivered = false;
    try { (void)failed.get(); }
    catch (const std::runtime_error&) { delivered = true; }
    if (!delivered || pending.size() != 100) return 1;
    for (int i = 0; i < 100; ++i) if (pending[i].get() != i) return 2;
    return 0;
}
''')


if __name__ == '__main__':
    unittest.main()
