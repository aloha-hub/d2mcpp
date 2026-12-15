#!/usr/bin/env python3
"""Compile explicitly marked Markdown examples in their declared standard mode."""
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
compiler = shlex.split(os.environ.get('CXX', ''))
if not compiler:
    compiler = [next((p for name in ('clang++', 'g++', 'c++') if (p := shutil.which(name))), '')]
assert compiler[0], 'A C++ compiler is required for documentation checks'
pattern = re.compile(r'<!-- cpp-check: std=(c\+\+\d+) expect=(pass|fail) -->\s*```cpp\n(.*?)\n```', re.S)
cases = []
for doc in sorted((ROOT / 'book/src').rglob('*.md')):
    source = doc.read_text(encoding='utf-8')
    for match in pattern.finditer(source):
        line = source.count('\n', 0, match.start()) + 1
        cases.append((doc, line, *match.groups()))
assert len(cases) >= 15, 'Expected marked examples are missing'
with tempfile.TemporaryDirectory(prefix='d2mcpp-doc-examples-') as directory:
    path = Path(directory) / 'example.cpp'
    path.write_text('#include <type_traits>\nstatic_assert(true, "compiler bootstrap");\n')
    subprocess.run([*compiler, '-std=c++11', '-pedantic-errors', '-fsyntax-only', str(path)], check=True)
    failures = []
    for doc, line, standard, expectation, code in cases:
        path.write_text(code + '\n', encoding='utf-8')
        standard_flag = 'c++2b' if standard == 'c++23' else standard
        result = subprocess.run([*compiler, '-std=' + standard_flag, '-pedantic-errors', '-fsyntax-only', str(path)],
                                text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
        success = result.returncode == 0
        if success != (expectation == 'pass'):
            failures.append(f'{doc.relative_to(ROOT)}:{line} ({standard}, expected {expectation})\n{result.stderr}')
    assert not failures, '\n'.join(failures)
print(f'DOC EXAMPLES PASS: {len(cases)} marked examples; success and failure expectations matched')
