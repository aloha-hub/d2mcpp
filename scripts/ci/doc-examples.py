#!/usr/bin/env python3
"""Validate marked chapter examples, including their C++23 behavior and coverage."""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
STANDARDS = ('c++11', 'c++14', 'c++17', 'c++20', 'c++23')
MARKER = re.compile(r'^\s*<!-- cpp-check: (.*?) -->\s*$')
INFRASTRUCTURE_ERROR = re.compile(
    r'file not found|No such file or directory|unable to execute|'
    r'unknown argument|unrecognized command.line option|invalid value.*-std|permission denied', re.I)


class CheckError(Exception):
    pass


@dataclass(frozen=True)
class Example:
    doc: Path
    line: int
    options: dict[str, str]
    code: str
    after: str = ''


def expectations(options):
    """The stated standard and C++23 are mandatory; reject adds older failures."""
    minimum = options['std']
    reject = options.get('reject', '').split(',') if options.get('reject') else []
    if minimum not in STANDARDS or any(s not in STANDARDS for s in reject):
        raise CheckError('unsupported standard')
    if any(STANDARDS.index(s) >= STANDARDS.index(minimum) for s in reject):
        raise CheckError('reject must list standards older than std')
    expected = options.get('expect', 'pass')
    latest = options.get('expect23', expected)
    if expected not in ('pass', 'fail') or latest not in ('pass', 'fail'):
        raise CheckError('expect and expect23 must be pass or fail')
    if minimum == 'c++23' and latest != expected:
        raise CheckError('conflicting C++23 expectations')
    matrix = {s: 'fail' for s in reject}
    matrix[minimum] = expected
    matrix['c++23'] = latest
    return sorted(matrix.items(), key=lambda pair: STANDARDS.index(pair[0]))


def parse_options(text):
    options = {}
    allowed = {'std', 'expect', 'expect23', 'reject', 'mode', 'headers', 'scope', 'files', 'diagnostic'}
    for token in shlex.split(text):
        key, separator, value = token.partition('=')
        if not separator or not value or key not in allowed or key in options:
            raise CheckError(f'invalid or duplicate option: {token}')
        options[key] = value
    if 'std' not in options:
        raise CheckError('std is required')
    expectations(options)
    if options.get('mode', 'compile') not in ('compile', 'link', 'run'):
        raise CheckError('mode must be compile, link or run')
    if options.get('scope', 'global') not in ('global', 'main'):
        raise CheckError('scope must be global or main')
    if options.get('files', 'single') not in ('single', 'split'):
        raise CheckError('files must be single or split')
    for header in filter(None, options.get('headers', '').split(',')):
        if not re.fullmatch(r'[A-Za-z0-9_/]+(?:\.h)?', header):
            raise CheckError(f'invalid header: {header}')
    if 'diagnostic' in options:
        try:
            re.compile(options['diagnostic'], re.I)
        except re.error as error:
            raise CheckError(f'invalid diagnostic pattern: {error}') from error
    return options


def parse_document(doc):
    lines = doc.read_text(encoding='utf-8').splitlines()
    examples = []
    index = 0
    fence = None
    while index < len(lines):
        line = lines[index]
        opening = re.match(r'^\s*(`{3,}|~{3,})', line)
        if fence:
            if re.fullmatch(r'\s*' + re.escape(fence[0]) + r'{'+str(fence[1])+r',}\s*', line):
                fence = None
            index += 1
            continue
        marker = MARKER.fullmatch(line)
        if not marker:
            if '<!-- cpp-check' in line:
                raise CheckError(f'{doc}:{index+1}: malformed or detached cpp-check marker')
            if opening:
                fence = opening[1][0], len(opening[1])
            index += 1
            continue
        number = index + 1
        try:
            options = parse_options(marker[1])
        except (CheckError, ValueError) as error:
            raise CheckError(f'{doc}:{number}: {error}') from error
        index += 1
        while index < len(lines) and not lines[index].strip():
            index += 1
        if index == len(lines) or lines[index].strip() != '```cpp':
            raise CheckError(f'{doc}:{number}: marker must precede a cpp code block')
        index += 1
        start = index
        while index < len(lines) and lines[index].strip() != '```':
            index += 1
        if index == len(lines):
            raise CheckError(f'{doc}:{number}: unclosed cpp code block')
        code = '\n'.join(lines[start:index])
        index += 1
        after = ''
        following = index
        while following < len(lines) and not lines[following].strip():
            following += 1
        if following < len(lines) and lines[following].strip() == '<!-- cpp-check-after:':
            start = following + 1
            following = start
            while following < len(lines) and lines[following].strip() != '-->':
                following += 1
            if following == len(lines):
                raise CheckError(f'{doc}:{number}: unclosed cpp-check-after comment')
            after = '\n'.join(lines[start:following])
            index = following + 1
        examples.append(Example(doc, number, options, code, after))
    return examples


def collect(root):
    source = root / 'book/src'
    chapters = sorted(p for pattern in ('cpp*', 'templates', 'concurrency', 'projects')
                      for p in source.glob(pattern + '/*.md'))
    if not chapters:
        raise CheckError('no technical chapters found; refusing an empty green run')
    summary = (source / 'SUMMARY.md').read_text(encoding='utf-8')
    listed = {source / name for name in re.findall(r'\]\(\./((?:cpp[^/]+|templates|concurrency|projects)/[^)]+\.md)\)', summary)}
    if listed != set(chapters):
        raise CheckError('technical chapters and SUMMARY.md differ:\n' +
                         '\n'.join(str(p.relative_to(root)) for p in sorted(listed ^ set(chapters))))
    examples = []
    for doc in sorted(source.rglob('*.md')):
        examples += parse_document(doc)
    coverage = {str(doc.relative_to(root)): sum(e.doc == doc for e in examples) for doc in chapters}
    missing = [doc for doc in chapters if not any(e.doc == doc and 'pass' in dict(expectations(e.options)).values()
                                                for e in examples)]
    if missing:
        raise CheckError('chapters need a marked success example:\n' + '\n'.join(str(p.relative_to(root)) for p in missing))
    return examples, coverage


def write_sources(example, directory):
    options = example.options
    if options.get('files') == 'split':
        if options.get('scope', 'global') != 'global' or options.get('headers') or example.after:
            raise CheckError('split-file examples must contain their own headers, context and checks')
        files = {}
        current = None
        for line in example.code.splitlines():
            match = re.fullmatch(r'// file: ([A-Za-z0-9_./-]+)', line)
            if match:
                current = Path(match[1])
                if current.is_absolute() or '..' in current.parts or current in files:
                    raise CheckError(f'unsafe or duplicate file: {current}')
                if current.suffix not in ('.cpp', '.hpp', '.h'):
                    raise CheckError(f'unsupported example file: {current}')
                files[current] = []
            elif current is not None:
                files[current].append(line)
            elif line.strip():
                raise CheckError('split example must start with // file: name')
        for name, lines in files.items():
            path = directory / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        sources = [directory / name for name in files if name.suffix == '.cpp']
        if len(sources) < 2:
            raise CheckError('split example requires at least two .cpp translation units')
        return sources
    headers = ''.join(f'#include <{h}>\n' for h in filter(None, options.get('headers', '').split(',')))
    code = example.code + '\n' + example.after + '\n'
    if options.get('scope') == 'main':
        code = 'int main() {\n' + code + '\n}\n'
    source = directory / 'example.cpp'
    source.write_text(headers + code, encoding='utf-8')
    return [source]


def check(example, standard, expected, compiler):
    result = dict(document=str(example.doc), line=example.line, standard=standard,
                  expected=expected, mode=example.options.get('mode', 'compile'), passed=False)
    try:
        with tempfile.TemporaryDirectory(prefix='d2mcpp-doc-example-') as temporary:
            directory = Path(temporary)
            sources = write_sources(example, directory)
            executable = directory / ('example.exe' if os.name == 'nt' else 'example')
            flag = 'c++2b' if standard == 'c++23' else standard
            command = [*compiler, '-std=' + flag, '-pedantic-errors', '-fdiagnostics-color=never', '-Werror=attributes']
            if os.name != 'nt':
                command += ['-pthread']
            if result['mode'] == 'compile':
                command += ['-fsyntax-only']
            command += [str(path) for path in sources]
            if result['mode'] != 'compile':
                command += ['-o', str(executable)]
            proc = subprocess.run(command, capture_output=True, text=True, timeout=30,
                                  env={**os.environ, 'LC_ALL': 'C'})
            diagnostic = proc.stderr
            if proc.returncode < 0 or INFRASTRUCTURE_ERROR.search(diagnostic):
                raise CheckError('compiler/infrastructure failure, not an expected C++ rejection:\n' + diagnostic)
            compiled = proc.returncode == 0
            if compiled != (expected == 'pass'):
                raise CheckError(f'expected {expected}, compiler exit {proc.returncode}\n{diagnostic}')
            if not compiled and example.options.get('diagnostic'):
                if not re.search(example.options['diagnostic'], diagnostic, re.I):
                    raise CheckError('rejection did not match diagnostic pattern:\n' + diagnostic)
            if result['mode'] == 'run' and compiled:
                run = subprocess.run([str(executable)], capture_output=True, text=True, timeout=10)
                if run.returncode != 0:
                    raise CheckError(f'program exit {run.returncode}\n{run.stdout}{run.stderr}')
            result['passed'] = True
    except (CheckError, OSError, subprocess.TimeoutExpired) as error:
        result['error'] = str(error)
    return result


def bootstrap(compiler):
    probe = Example(Path('<compiler-runtime-probe>'), 1, {'mode': 'run'}, '''
#include <exception>
int main() {
    auto error = std::make_exception_ptr(7);
    try { std::rethrow_exception(error); }
    catch (int value) { return value != 7; }
    return 1;
}
''')
    result = check(probe, 'c++11', 'pass', compiler)
    if not result['passed']:
        raise CheckError('compiler/runtime bootstrap failed; check CXX, headers and runtime libraries:\n' + result['error'])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, epilog='Authoring guide: docs/documentation-testing.md')
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--tsan', action='store_true',
                        help='run concurrency and project examples with ThreadSanitizer')
    parser.add_argument('--report', type=Path, help='write per-example results and chapter coverage as JSON')
    args = parser.parse_args(argv)
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    compiler = shlex.split(os.environ.get('CXX', ''))
    if not compiler:
        compiler = [next((path for name in ('clang++', 'g++', 'c++') if (path := shutil.which(name))), '')]
    if not compiler[0]:
        parser.error('a C++ compiler is required')
    examples, coverage = collect(ROOT)
    if args.tsan:
        examples = [e for e in examples if e.doc.parent.name in ('concurrency', 'projects')
                    and e.options.get('mode') == 'run' and e.options.get('expect', 'pass') == 'pass']
        if not examples:
            raise CheckError('no runnable concurrency or project examples')
        selected = {str(e.doc.relative_to(ROOT)) for e in examples}
        coverage = {path: count for path, count in coverage.items() if path in selected}
        compiler.extend(['-g', '-O1', '-fno-omit-frame-pointer', '-fsanitize=thread'])
        os.environ['TSAN_OPTIONS'] = 'halt_on_error=1:exitcode=66'
    bootstrap(compiler)
    tasks = [(e, standard, expected) for e in examples
             for standard, expected in expectations(e.options) if not args.tsan or expected == 'pass']
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda task: check(*task, compiler), tasks))
    for result in results:
        result['document'] = str(Path(result['document']).relative_to(ROOT))
    failures = [result for result in results if not result['passed']]
    report = dict(compiler=compiler, examples=len(examples), checks=len(results), chapters=len(coverage),
                  coverage=coverage, failures=len(failures), results=results)
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    for result in failures:
        diagnostic = result['error']
        if len(diagnostic) > 4000:
            diagnostic = diagnostic[:4000] + '\n[diagnostic truncated; use --report for the complete error]'
        print(f"FAIL {result['document']}:{result['line']} [{result['standard']}, {result['mode']}]\n{diagnostic}")
    print(f"DOC EXAMPLES {'FAIL' if failures else 'PASS'}: {len(examples)} examples, "
          f"{len(results)} standard checks, {len(coverage)}/{len(coverage)} chapters, {len(failures)} failures")
    return int(bool(failures))


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (CheckError, OSError, subprocess.SubprocessError) as error:
        raise SystemExit(f'DOC EXAMPLES ERROR: {error}\nSee docs/documentation-testing.md')
