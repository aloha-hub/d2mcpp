"""Keep the marked lab, its two starter files and its solution synchronized."""
from pathlib import Path
import re
import unittest

if __package__:
    from .test_concurrency import checker
else:
    from test_concurrency import checker

ROOT = Path(__file__).resolve().parents[2]
MARKER = '<!-- exercise: 1 -->'
BLANK = 'D2X_YOUR_ANSWER'


def find_labs(base):
    return {doc.relative_to(base).with_suffix('') for doc in base.glob('*/*.md')
            if MARKER in doc.read_text(encoding='utf-8')}


class LabParity(unittest.TestCase):
    def test_advanced_labs(self):
        zh, en = ROOT / 'book/src', ROOT / 'book/en/src'
        keys = find_labs(zh)
        self.assertTrue(keys)
        self.assertEqual(keys, find_labs(en))
        # Language chapters already include other multi-part exercises.
        for mod in ('templates', 'concurrency', 'projects'):
            self.assertEqual({key for key in keys if key.parts[0] == mod},
                             {Path(mod) / f.parent.name
                              for f in (ROOT / 'solutions/tests' / mod).glob('*/1.cpp')})
        for key in sorted(keys):
            with self.subTest(lab=key):
                self.check_lab(key, zh, en)

    def check_lab(self, key, zh, en):
        module, slug = key.parts
        cmd = f'd2x checker {module}-{slug}-1'
        reference = (ROOT / 'solutions/tests' / key / '1.cpp').read_text(encoding='utf-8')
        body = reference.split('import d2x;')[1].split('int main()')[0].strip()
        self.assertNotIn(BLANK, reference)
        self.assertNotIn('d2x::wait()', reference)
        written = []
        for base, src in ((zh, 'src'), (en, 'src/en')):
            article = (base / key).with_suffix('.md')
            text = article.read_text(encoding='utf-8')
            self.assertEqual(text.count(MARKER), 1)
            line = text.split(MARKER)[0].count('\n') + 2
            example, = [ex for ex in checker.parse_document(article) if ex.line == line]
            self.assertEqual(example.options['mode'], 'run')
            self.assertEqual(re.sub(r'^#include[^\n]*\n', '', example.code, flags=re.M).strip(),
                             body + '\n\nint main() { return !run_case(); }')
            path = f'{src}/{module}/tests/{slug}/1.cpp'
            self.assertIn('/' + path + ')', text)
            exercise = (ROOT / path).read_text(encoding='utf-8')
            self.assertIn(cmd, exercise)
            self.assertEqual(exercise.count('d2x::wait();'), 1)
            starter = exercise.split('import d2x;')[1].split('int main()')[0].strip()
            self.assertIn(BLANK, starter)
            # Every edit must be a single-line fill. Anchor unchanged segments,
            # including the assertions, so a weaker answer cannot pass unnoticed.
            pattern = r'[^\n]+?'.join(re.escape(part) for part in starter.split(BLANK))
            self.assertIsNotNone(re.fullmatch(pattern, body), 'edits outside the blanks')
            written.append((example.code, example.options, starter))
        self.assertEqual(*written)

