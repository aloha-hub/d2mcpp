"""Try plausible wrong answers against the same code that students run."""
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]

# Each mutation was accepted by the original exercise. A diagnostic is required
# for compile-time rejection. Runtime rejections must return exactly 1, never hang.
CASES = {
    'cpp14/10-shared-lock': (
        ['unique_lock', 'shared_lock'], 1, 'unique_lock', 'read requires shared_lock'),
    'cpp17/14-detection': (
        ['void_t', 'const T&', 'has_size<T>::value'], 1, 'const T&&', 'detect size on const T&'),
    'concurrency/14-mailbox': (
        ['!messages.empty()', 'holds_alternative<Stop>'], 0, 'closed', None),
    'concurrency/15-cooperative-stop': (
        ['notify_all', 'stopped = true', 'stopped'], 0, 'notify_one', None),
}


def implementation(file):
    return file.read_text(encoding='utf-8').split('import d2x;')[1].split('int main()')[0].strip()


def fill(body, args):
    answers = iter(args)
    return re.sub('D2X_YOUR_ANSWER', lambda _: next(answers), body)


class ExerciseContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cxx = shlex.split(os.environ.get('CXX', '')) or [shutil.which('clang++') or 'g++']

    def check_program(self, code, status, diagnostic=None):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / 'exercise.cpp'
            exe = Path(temp) / 'exercise'
            source.write_text(code + '\nint main() { return !run_case(); }\n', encoding='utf-8')
            result = subprocess.run([*self.cxx, '-std=c++2b', '-pthread', str(source), '-o', str(exe)],
                                    capture_output=True, text=True, timeout=45)
            if diagnostic:
                self.assertGreater(result.returncode, 0, 'wrong answer compiled')
                self.assertIn(diagnostic, result.stderr)
                return
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(subprocess.run([str(exe)], timeout=10).returncode, status)

    def test_reference_and_near_miss(self):
        for key, (answers, index, wrong, diagnostic) in CASES.items():
            with self.subTest(topic=key):
                module, slug = key.split('/')
                body, translated = [implementation(ROOT / prefix / module / 'tests' / slug / '0.cpp')
                                    for prefix in ('src', 'src/en')]
                self.assertEqual(body, translated)
                self.assertEqual(body.count('D2X_YOUR_ANSWER'), len(answers))
                correct = fill(body, answers)
                self.assertEqual(correct, implementation(ROOT / 'solutions/tests' / key / '0.cpp'))
                article = (ROOT / 'book/src' / (key + '.md')).read_text(encoding='utf-8')
                headers = '\n'.join(re.findall(r'^#include <[^>]+>', article, re.M)) + '\n'
                self.check_program(headers + correct, 0)
                mutated = answers.copy()
                mutated[index] = wrong
                self.check_program(headers + fill(body, mutated), 1, diagnostic)
