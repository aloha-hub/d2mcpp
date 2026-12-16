"""Regression tests for rejecting false-green documentation checks."""
import importlib.util
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location('doc_examples', Path(__file__).with_name('doc-examples.py'))
checker = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = checker
SPEC.loader.exec_module(checker)


class AnnotationTests(unittest.TestCase):
    def parse(self, content):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'chapter.md'
            path.write_text(content, encoding='utf-8')
            return checker.parse_document(path)

    def test_version_boundary_has_separate_latest_expectation(self):
        options = checker.parse_options('std=c++17 expect=pass expect23=fail')
        self.assertEqual(checker.expectations(options), [('c++17', 'pass'), ('c++23', 'fail')])

    def test_minimum_older_rejection_and_latest_are_all_checked(self):
        options = checker.parse_options('std=c++17 reject=c++11,c++14')
        self.assertEqual(checker.expectations(options), [('c++11', 'fail'), ('c++14', 'fail'),
                                                        ('c++17', 'pass'), ('c++23', 'pass')])

    def test_invalid_annotations_fail_instead_of_disappearing(self):
        for options in ('std=c++17 exepct=pass', 'std=c++17 std=c++20', 'std=c++26',
                        'std=c++14 reject=c++17', 'std=c++23 expect=pass expect23=fail',
                        'std=c++11 mode=unknown', 'std=c++11 diagnostic="["'):
            with self.subTest(options=options), self.assertRaises(checker.CheckError):
                checker.parse_options(options)

    def test_marker_without_block_and_unclosed_block_fail(self):
        for content in ('<!-- cpp-check: std=c++11 -->\ntext',
                        '<!-- cpp-check: std=c++11 -->\n```cpp\nint n;'):
            with self.subTest(content=content), self.assertRaises(checker.CheckError):
                self.parse(content)

    def test_marker_example_inside_markdown_fence_is_ignored(self):
        self.assertEqual(self.parse('````markdown\n<!-- cpp-check: std=c++11 -->\n```cpp\nint n;\n```\n````\n'), [])

    def test_after_checks_remain_attached_to_the_actual_block(self):
        examples = self.parse('<!-- cpp-check: std=c++11 scope=main -->\n```cpp\nint n=1;\n```\n'
                              '<!-- cpp-check-after:\nreturn n != 1;\n-->\n')
        self.assertEqual(len(examples), 1)
        self.assertIn('int n=1;', examples[0].code)
        self.assertIn('return n != 1;', examples[0].after)

    def test_detached_after_checks_are_not_silently_ignored(self):
        with self.assertRaises(checker.CheckError):
            self.parse('<!-- cpp-check-after:\nstatic_assert(false, "lost");\n-->')

    def test_split_files_cannot_escape_the_example_directory_or_overwrite(self):
        for code in ('// file: ../outside.cpp\nint n;', '// file: a.cpp\nint n;\n// file: a.cpp\nint m;'):
            example = checker.Example(Path('chapter.md'), 1, {'files': 'split'}, code)
            with tempfile.TemporaryDirectory() as folder, self.assertRaises(checker.CheckError):
                checker.write_sources(example, Path(folder))

    def test_empty_missing_or_only_negative_chapters_cannot_pass_coverage(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            with self.assertRaises(checker.CheckError):
                checker.collect(root)
            source = root / 'book/src'
            (source / 'cpp11').mkdir(parents=True)
            (source / 'SUMMARY.md').write_text('- [Chapter](./cpp11/example.md)\n')
            chapter = source / 'cpp11/example.md'
            chapter.write_text('No marked example\n')
            with self.assertRaises(checker.CheckError):
                checker.collect(root)
            chapter.write_text('<!-- cpp-check: std=c++11 expect=fail -->\n```cpp\ninvalid;\n```\n')
            with self.assertRaises(checker.CheckError):
                checker.collect(root)

    def test_unlisted_chapter_cannot_be_hidden_from_coverage(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = root / 'book/src'
            (source / 'cpp11').mkdir(parents=True)
            (source / 'SUMMARY.md').write_text('')
            (source / 'cpp11/example.md').write_text('<!-- cpp-check: std=c++11 -->\n```cpp\nint n;\n```\n')
            with self.assertRaises(checker.CheckError):
                checker.collect(root)


    def test_concurrency_chapters_require_listing_and_a_success_example(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = root / 'book/src'
            (source / 'cpp11').mkdir(parents=True)
            (source / 'concurrency').mkdir()
            success = '<!-- cpp-check: std=c++11 -->\n```cpp\nint n;\n```\n'
            (source / 'cpp11/example.md').write_text(success)
            chapter = source / 'concurrency/queue.md'
            chapter.write_text(success)
            summary = source / 'SUMMARY.md'
            summary.write_text('- [Language](./cpp11/example.md)\n')
            with self.assertRaisesRegex(checker.CheckError, 'SUMMARY'):
                checker.collect(root)
            summary.write_text(summary.read_text() + '- [Queue](./concurrency/queue.md)\n')
            chapter.write_text('<!-- cpp-check: std=c++11 expect=fail -->\n```cpp\ninvalid;\n```\n')
            with self.assertRaisesRegex(checker.CheckError, 'success example'):
                checker.collect(root)
            chapter.write_text(success)
            examples, coverage = checker.collect(root)
            self.assertEqual(len(examples), 2)
            self.assertEqual(coverage['book/src/concurrency/queue.md'], 1)


class ExecutionTests(unittest.TestCase):
    def example(self, **options):
        return checker.Example(Path('chapter.md'), 1, {'std': 'c++11', **options}, 'int main() { return 0; }')

    def test_missing_header_cannot_satisfy_an_expected_rejection(self):
        with patch.object(checker.subprocess, 'run', return_value=subprocess.CompletedProcess([], 1, '',
                          "fatal error: 'missing.hpp' file not found")):
            result = checker.check(self.example(expect='fail'), 'c++11', 'fail', ['compiler'])
        self.assertFalse(result['passed'])
        self.assertIn('infrastructure', result['error'])

    def test_runtime_bootstrap_failure_stops_example_checks(self):
        with patch.object(checker, 'check', return_value={'passed': False, 'error': 'incompatible runtime'}):
            with self.assertRaisesRegex(checker.CheckError, 'compiler/runtime bootstrap failed'):
                checker.bootstrap(['compiler'])

    def test_wrong_rejection_reason_fails(self):
        with patch.object(checker.subprocess, 'run', return_value=subprocess.CompletedProcess([], 1, '', 'error: unrelated type')):
            result = checker.check(self.example(diagnostic='deleted'), 'c++11', 'fail', ['compiler'])
        self.assertFalse(result['passed'])
        self.assertIn('diagnostic pattern', result['error'])

    def test_crashed_compiler_cannot_satisfy_an_expected_rejection(self):
        with patch.object(checker.subprocess, 'run', return_value=subprocess.CompletedProcess([], -11, '', 'crash')):
            self.assertFalse(checker.check(self.example(), 'c++11', 'fail', ['compiler'])['passed'])

    def test_timeout_fails_instead_of_becoming_a_rejection(self):
        with patch.object(checker.subprocess, 'run', side_effect=subprocess.TimeoutExpired('compiler', 30)):
            self.assertFalse(checker.check(self.example(), 'c++11', 'fail', ['compiler'])['passed'])

    def test_compile_only_does_not_run_a_dangerous_example(self):
        example = checker.Example(Path('chapter.md'), 1, {'std': 'c++11'}, 'int main() { for (;;) {} }')
        with patch.object(checker.subprocess, 'run', return_value=subprocess.CompletedProcess([], 0, '', '')) as run:
            self.assertTrue(checker.check(example, 'c++11', 'pass', ['compiler'])['passed'])
            self.assertEqual(run.call_count, 1)
            self.assertIn('-fsyntax-only', run.call_args.args[0])

    def test_expected_older_standard_rejection_is_never_executed(self):
        with patch.object(checker.subprocess, 'run', return_value=subprocess.CompletedProcess([], 1, '', 'error: C++17 required')) as run:
            self.assertTrue(checker.check(self.example(mode='run'), 'c++14', 'fail', ['compiler'])['passed'])
            self.assertEqual(run.call_count, 1)

    def test_nonzero_program_exit_is_a_failure(self):
        with patch.object(checker.subprocess, 'run', side_effect=[subprocess.CompletedProcess([], 0, '', ''),
                                                                subprocess.CompletedProcess([], 7, '', '')]):
            self.assertFalse(checker.check(self.example(mode='run'), 'c++11', 'pass', ['compiler'])['passed'])

    def test_real_compiler_distinguishes_compile_link_and_run(self):
        compiler = shlex.split(os.environ.get('CXX', ''))
        if not compiler:
            compiler = [next((p for name in ('clang++', 'g++', 'c++') if (p := shutil.which(name))), '')]
        if not compiler[0]:
            self.skipTest('no C++ compiler available')
        code = 'extern int missing; int main() { return missing; }'
        compile_only = checker.Example(Path('chapter.md'), 1, {}, code)
        link = checker.Example(Path('chapter.md'), 1, {'mode': 'link', 'diagnostic': 'undefined|unresolved'}, code)
        self.assertTrue(checker.check(compile_only, 'c++11', 'pass', compiler)['passed'])
        self.assertTrue(checker.check(link, 'c++11', 'fail', compiler)['passed'])
        returns_error = checker.Example(Path('chapter.md'), 1, {'mode': 'run'}, 'int main() { return 7; }')
        self.assertFalse(checker.check(returns_error, 'c++11', 'pass', compiler)['passed'])


if __name__ == '__main__':
    unittest.main()
