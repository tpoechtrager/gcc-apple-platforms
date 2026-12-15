#!/usr/bin/env python3
"""Run gcc.c-torture/execute through a compiler and the armv7 emulator.

    run-torture.py run [options] -o <result file>
    run-torture.py compare <old result> <new result>

One line per test in the result file, sorted by name:

    PASS <test>
    FAIL <test> <reason>        compiled, linked, ran, but the program failed
    NOLINK <test> <reason>
    NOCOMPILE <test> <reason>
    UNSUPPORTED <test> <reason> skipped by a dg- directive or a missing feature

Test names are <group>/<file>, groups: execute, ieee, builtins.

The compiler and linker are parameters. --cc and --ld are command lines
(split like a shell). The compiler gets <flags> -c <src> -o <obj>, the
linker gets -o <exe> <objs>. The directives dg-options, dg-additional-options,
dg-skip-if, dg-require-effective-target and dg-do (compile) are honored;
dg-xfail-* and dg-add-options are ignored. Effective targets not listed in
UNSUPPORTED_TARGETS or --unsupported count as supported.
"""
import argparse
import concurrent.futures
import fnmatch
import os
import re
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_SRC = os.path.join(os.environ.get(
    'G', os.path.dirname(os.path.dirname(HERE))),
    'gcc/testsuite/gcc.c-torture/execute')
ARCH = os.environ.get('EMU_ARCH', 'armv6')
TRIPLE = ('aarch64-apple-darwin27.3' if ARCH == 'arm64' else 'arm64_32-apple-darwin27.3' if ARCH == 'arm64_32'
          else 'x86_64-apple-darwin27.3' if ARCH == 'x86_64' else ARCH + '-apple-darwin10')
UNSUPPORTED_TARGETS = {
    # No 128-bit integers, no decimal float, no real files or mmap in the
    # emulator, long and expensive tests are off like in GCC's default run.
    'int128', 'dfp', 'dfprt', 'run_expensive_tests', 'fileio', 'mmap',
    'unwrapped', 'freestanding', 'alias', 'weak', 'signal', 'ia32', 'ptr32plus_dummy',
}
# Effective targets in a dg-skip-if or target selector that are true for armv7
# iOS; every other bare word is false.
TRUE_WORDS = {'ilp32', 'int32plus', 'ptr32plus', 'size20plus', 'size24plus', 'size32plus',
              'arm32'} | ({'arm_neon'} if not TRIPLE.startswith('armv6') else set())
if ARCH == 'arm64':
    # LP64, no 32-bit ARM targets. NEON is not an effective target of arm64.
    TRUE_WORDS = {'lp64', 'int32plus', 'ptr32plus', 'size20plus', 'size24plus', 'size32plus'}
    # __int128 and the expensive tests run natively on arm64 (no 128-bit helper gap in the emulator).
    UNSUPPORTED_TARGETS = UNSUPPORTED_TARGETS - {'int128', 'run_expensive_tests'}
if ARCH == 'arm64_32':
    # ILP32 (32-bit pointers, 64-bit long long), AArch64 code: no 32-bit ARM target, no NEON effective
    # target. __int128 and the expensive tests run like on arm64.
    TRUE_WORDS = {'ilp32', 'int32plus', 'ptr32plus', 'size20plus', 'size24plus', 'size32plus'}
    UNSUPPORTED_TARGETS = UNSUPPORTED_TARGETS - {'int128', 'run_expensive_tests'}
if ARCH == 'x86_64':
    # LP64, SSE2 (the baseline), __int128 and x87 long double; the expensive tests run like on arm64.
    TRUE_WORDS = {'lp64', 'int32plus', 'ptr32plus', 'size20plus', 'size24plus', 'size32plus', 'sse', 'sse2',
                  'x86_64-*-*'}
    UNSUPPORTED_TARGETS = UNSUPPORTED_TARGETS - {'int128', 'run_expensive_tests'}
# Flags GCC's .exp files add for the groups.
GROUP_FLAGS = {
    'gcc': {'execute': '', 'ieee': '-fno-inline',
            'builtins': '-fno-tree-dse -fno-tree-loop-distribute-patterns -fno-tracer '
                        '-fno-ipa-ra -fno-inline-functions'},
    'clang': {'execute': '', 'ieee': '-fno-inline', 'builtins': '-fno-inline-functions'},
}
# The tests are old C. GCC 16 defaults to C23 and, like Clang 23, makes some
# old constructs errors. Clang 23 makes these errors; GCC 16 accepts them as the
# tests were written (they carry -fpermissive or similar where it matters).
GCC_COMPAT = '-std=gnu17 -fpermissive'
CLANG_COMPAT = ('-Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion '
                '-Wno-incompatible-pointer-types -Wno-return-mismatch -Wno-deprecated-non-prototype')
EXIT_REASONS = {
    111: 'undefined instruction', 112: 'read fault', 113: 'write fault',
    114: 'fetch fault', 115: 'protection fault', 116: 'alignment fault',
    117: 'time limit', 118: 'bad image', 119: 'loader error',
    120: 'bad system call', 121: 'cpu exception', 134: 'abort',
}


# ---- Tcl-ish parsing of dg- directives ----

def tcl_words(s):
    """Split a Tcl list. Braced words come back without the braces."""
    out, i, n = [], 0, len(s)
    while i < n:
        while i < n and s[i].isspace():
            i += 1
        if i >= n:
            break
        if s[i] == '{':
            depth, j = 1, i + 1
            while j < n and depth:
                depth += (s[j] == '{') - (s[j] == '}')
                j += 1
            out.append(s[i + 1:j - 1])
            i = j
        elif s[i] == '"':
            j = i + 1
            while j < n and s[j] != '"':
                j += 2 if s[j] == '\\' else 1
            out.append(s[i + 1:j])
            i = j + 1
        else:
            j = i
            while j < n and not s[j].isspace():
                j += 1
            out.append(s[i:j])
            i = j
    return out


def directives(text):
    """Yield the word lists of all { dg-... } directives of a source file."""
    for m in re.finditer(r'\{\s*(dg-[\w-]+)', text):
        start = m.start()
        depth, j = 0, start
        while j < len(text):
            c = text[j]
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    break
            j += 1
        else:
            continue
        yield tcl_words(text[start + 1:j])


def target_matches(sel, unsupported):
    """Evaluate a Tcl target selector against armv7 Darwin."""
    toks = re.findall(r'[{}!]|&&|\|\||[^\s{}!&|]+', sel)
    pos = [0]

    def peek():
        return toks[pos[0]] if pos[0] < len(toks) else None

    def nxt():
        t = peek()
        pos[0] += 1
        return t

    def expr_or():
        v = expr_and()
        while peek() == '||':
            nxt()
            v = expr_and() or v
        return v

    def expr_and():
        v = unary()
        while peek() == '&&':
            nxt()
            v = unary() and v
        return v

    def unary():
        if peek() == '!':
            nxt()
            return not unary()
        if peek() == '{':
            nxt()
            v = expr_or()
            if peek() == '}':
                nxt()
            return v
        w = nxt()
        if w is None:
            return True
        if '-' in w or '*' in w or '?' in w:
            return fnmatch.fnmatchcase(TRIPLE, w)
        return w in TRUE_WORDS and w not in unsupported
    return expr_or()


def selector_ok(word, unsupported):
    """A trailing { target <selector> } or { xfail ... } of a directive."""
    w = tcl_words(word)
    if w and w[0] == 'target':
        return target_matches(' '.join(w[1:]), unsupported)
    return True


def flags_match(flags, patterns):
    return any(fnmatch.fnmatchcase(flags, p) for p in tcl_words(patterns)) if patterns else False


class Test:
    def __init__(self, group, path, srcs, extra):
        self.group = group
        self.name = '%s/%s' % (group, os.path.basename(path))
        self.path = path
        self.srcs = srcs
        self.extra = extra


def analyze(test, flags, unsupported):
    """Return (reason or None, extra flags, compile_only)."""
    text = open(test.path, errors='replace').read()
    opts, only_compile = [], False
    for d in directives(text):
        name, args = d[0], d[1:]
        if name in ('dg-options', 'dg-additional-options'):
            if len(args) >= 2 and not selector_ok(args[1], unsupported):
                continue
            if args:
                opts.append(args[0])
        elif name == 'dg-do':
            if args and args[0] in ('compile', 'assemble'):
                if len(args) >= 2 and not selector_ok(args[1], unsupported):
                    continue
                only_compile = True
        elif name == 'dg-require-effective-target':
            w = args[0] if args else ''
            if w in unsupported or w in UNSUPPORTED_TARGETS:
                return 'needs %s' % w, [], False
        elif name == 'dg-skip-if':
            # dg-skip-if reason { targets } { include flags } { exclude flags }
            targets = args[1] if len(args) > 1 else '*-*-*'
            inc = args[2] if len(args) > 2 else '*'
            exc = args[3] if len(args) > 3 else ''
            if not target_matches(targets, unsupported):
                continue
            if inc.strip() in ('', '*') or flags_match(flags, inc):
                if not (exc.strip() and flags_match(flags, exc)):
                    return 'dg-skip-if %s' % (args[0] or targets), [], False
    return None, opts, only_compile


def collect(src, groups):
    tests = []
    if 'execute' in groups:
        for f in sorted(os.listdir(src)):
            if f.endswith('.c'):
                tests.append(Test('execute', os.path.join(src, f), [os.path.join(src, f)], []))
    if 'ieee' in groups:
        d = os.path.join(src, 'ieee')
        for f in sorted(os.listdir(d)):
            if f.endswith('.c'):
                tests.append(Test('ieee', os.path.join(d, f), [os.path.join(d, f)], []))
    if 'builtins' in groups:
        d = os.path.join(src, 'builtins')
        main = os.path.join(d, 'lib', 'main.c')
        for f in sorted(os.listdir(d)):
            if f.endswith('.c') and not f.endswith('-lib.c'):
                p = os.path.join(d, f)
                srcs = [p]
                lib = p[:-2] + '-lib.c'
                if os.path.exists(lib):
                    srcs.append(lib)
                srcs.append(main)
                tests.append(Test('builtins', p, srcs, []))
    return tests


def sh(cmd, timeout):
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout,
                           stdin=subprocess.DEVNULL)
        return p.returncode, p.stdout.decode(errors='replace')
    except subprocess.TimeoutExpired:
        return -1, 'timeout'


def first_error(out):
    for l in out.splitlines():
        if 'error' in l.lower() or 'undefined' in l.lower() or 'Undefined' in l or l.startswith('  "_'):
            return re.sub(r'^.*?(error|undefined)', r'\1', l, count=1, flags=re.I)[:100]
    return ''.join(out.splitlines()[:1])[:100]


def run_one(test, args, workdir, group_flags):
    flags = ' '.join([args.flags, group_flags[test.group], CLANG_COMPAT if args.preset == 'clang' else GCC_COMPAT]).strip()
    reason, opts, only_compile = analyze(test, flags, set(args.unsupported.split(',')))
    if reason:
        return 'UNSUPPORTED', test.name, reason
    allflags = shlex.split(flags) + [x for o in opts for x in shlex.split(o)] + ['-w']
    base = os.path.join(workdir, test.name.replace('/', '__'))
    objs = []
    for i, s in enumerate(test.srcs):
        o = '%s.%d.o' % (base, i)
        rc, out = sh(shlex.split(args.cc) + allflags + ['-c', s, '-o', o, '-I' + os.path.dirname(test.path)], 120)
        if rc != 0 or not os.path.exists(o):
            open(base + '.cc.log', 'w').write(out)
            return 'NOCOMPILE', test.name, first_error(out)
        objs.append(o)
    if only_compile:
        _cleanup(base)
        return 'PASS', test.name, 'compile only'
    exe = base + '.exe'
    rc, out = sh(shlex.split(args.ld) + ['-o', exe] + objs, 120)
    if rc != 0 or not os.path.exists(exe):
        open(base + '.ld.log', 'w').write(out)
        return 'NOLINK', test.name, first_error(out)
    rc, out = sh(shlex.split(loader_path(args.run)) + ['--timeout', str(args.timeout), exe], args.timeout + 30)
    if rc == 0:
        _cleanup(base)
        return 'PASS', test.name, ''
    open(base + '.run.log', 'w').write(out)
    reason = EXIT_REASONS.get(rc, 'exit %d' % rc)
    return 'FAIL', test.name, reason


def _cleanup(base):
    for f in os.listdir(os.path.dirname(base)):
        if f.startswith(os.path.basename(base) + '.'):
            os.unlink(os.path.join(os.path.dirname(base), f))


def read_result(path):
    r = {}
    for l in open(path):
        p = l.rstrip('\n').split(' ', 2)
        if len(p) >= 2:
            r[p[1]] = p[0]
    return r


def cmd_compare(a):
    old, new = read_result(a.old), read_result(a.new)
    reg = [(n, old[n], new.get(n, 'MISSING')) for n in sorted(old) if old[n] == 'PASS' and new.get(n) != 'PASS']
    imp = [n for n in sorted(new) if new[n] == 'PASS' and old.get(n) != 'PASS']
    for n, o, w in reg:
        print('REGRESSION %s: %s -> %s' % (n, o, w))
    for n in imp:
        print('improved   %s: %s -> PASS' % (n, old.get(n, 'MISSING')))
    print('%d regressions, %d improvements' % (len(reg), len(imp)))
    return 1 if reg else 0


def cmd_run(a):
    src = a.src
    groups = a.groups.split(',')
    group_flags = GROUP_FLAGS[a.preset]
    tests = collect(src, groups)
    if a.filter:
        tests = [t for t in tests if any(fnmatch.fnmatch(t.name, f) for f in a.filter.split(','))]
    workdir = a.work
    shutil.rmtree(workdir, ignore_errors=True)
    os.makedirs(workdir)
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as ex:
        futs = [ex.submit(run_one, t, a, workdir, group_flags) for t in tests]
        for f in futs:
            results.append(f.result())
    results.sort(key=lambda r: r[1])
    with open(a.output, 'w') as fh:
        for st, name, why in results:
            fh.write(('%s %s %s' % (st, name, why)).rstrip() + '\n')
    counts = {}
    for st, _, _ in results:
        counts[st] = counts.get(st, 0) + 1
    print(' '.join('%s=%d' % kv for kv in sorted(counts.items())))
    return 0


def loader_path(run):
    """A relative loader path is relative to the emulator directory."""
    if run.split()[0].startswith('/'):
        return run
    return os.path.join(os.path.dirname(HERE), run)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    r = sub.add_parser('run')
    r.add_argument('--src', default=DEFAULT_SRC, help='gcc.c-torture/execute directory')
    r.add_argument('--cc', default=os.path.join(HERE, 'clang-ref'))
    r.add_argument('--ld', default=os.path.join(HERE, 'link-static'))
    r.add_argument('--run', default=os.environ.get('EMU_RUN', 'emu-run'),
                   help='the loader, relative to macho-emu or an absolute path (default: $EMU_RUN, else emu-run)')
    r.add_argument('--flags', default='-O2', help='flags for every test, for example "-O2 -marm"')
    r.add_argument('--groups', default='execute,ieee,builtins')
    r.add_argument('--preset', default='clang', choices=sorted(GROUP_FLAGS),
                   help='extra flags of the ieee and builtins groups')
    r.add_argument('--unsupported', default='', help='more effective targets to treat as missing')
    r.add_argument('--timeout', type=int, default=10, help='seconds per program run')
    r.add_argument('--jobs', type=int, default=16)
    r.add_argument('--filter', help='glob on <group>/<file>, several separated by commas')
    r.add_argument('--work', default=os.path.join(os.environ.get('TMPDIR', '/tmp'), 'torture'))
    r.add_argument('-o', '--output', required=True)
    c = sub.add_parser('compare')
    c.add_argument('old')
    c.add_argument('new')
    a = ap.parse_args()
    return cmd_compare(a) if a.cmd == 'compare' else cmd_run(a)


if __name__ == '__main__':
    sys.exit(main())
