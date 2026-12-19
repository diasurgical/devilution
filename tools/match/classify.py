#!/usr/bin/env python3
"""Tell real code differences from compiler-state noise (VC4.2, Diablo 1.00-1.04).

VC4.2 picks registers and operand order by how many names were declared before, modulo 32. This compiles every file
with failing functions alone with 0..31 unused names added after its includes, and for what is still open 0..31 before
the first failing function, and sorts the functions that do not match in BUILDDIR:

    state   some number of names gives retail's code: the source is right, leave it alone
    order   the best variant has retail's instructions (mnemonics) in another order: statement or operand order
    code    the best variant still has other instructions: look at the source, smallest first

    classify.py VER BUILDDIR [--jobs N] [--json FILE] [FUNC...]

BUILDDIR is a full build (build.sh). "state" is proof for the code only: addresses are masked, so a wrong global or
string does not show. Single-file compiles differ from the full build for some functions, so "code" is a strong hint,
not proof. Nothing in the repository is changed.
"""
import argparse
import collections
import concurrent.futures as cf
import difflib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402
from compare import compare  # noqa: E402
from declsearch import compile_one  # noqa: E402


def mnemonics(code):
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(code)
        f.flush()
        out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '--no-show-raw-insn', f.name],
                             capture_output=True, text=True).stdout
    return [m.group(1) for m in re.finditer(r'^\s*[0-9a-f]+:\t(\S+)', out, re.M)]


def insert_point(L, names):
    """Line of the first definition of one of names, above its comment and preprocessor lines."""
    pat = re.compile(r'^(static )?[A-Za-z_][\w \*]*[\s\*](%s)\(' % '|'.join(map(re.escape, names)))
    for i, l in enumerate(L):
        if pat.match(l) and not l.rstrip().endswith(';'):
            d = 0
            j = i
            while j > 0 and (L[j - 1].startswith(('/**', ' *', '//', 'static', '__', 'PAD_NAMES')) or L[j - 1].startswith('#')):
                j -= 1
                d += L[j].startswith('#endif') - L[j].startswith('#if')
            return j if d == 0 else i
    return None


def after_includes(L):
    """Line after the file's leading includes and first PAD_NAMES block."""
    k = max(i for i, l in enumerate(L[:60]) if l.startswith('#include') and '.inc' not in l)
    d = 0
    for i, l in enumerate(L[:k + 1]):
        d += l.startswith('#if') - l.startswith('#endif')
    while d > 0:
        k += 1
        d -= L[k].startswith('#endif')
    return k + 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('build')
    ap.add_argument('funcs', nargs='*')
    ap.add_argument('--jobs', type=int, default=10)
    ap.add_argument('--json')
    a = ap.parse_args()
    exe, cfg = retail(a.ver)
    pe = PE(exe)
    where = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
    todo = collections.defaultdict(set)
    for n, v in compare(a.ver, a.build).items():
        n = n.split('::')[-1]
        if v and v['obj'] != 'render' and (not a.funcs or n in a.funcs):
            todo[v['obj']].add(n)
    pre = dict(re.findall(r'^PADPRE_(\w+) = (/D "PAD_PRE=\d+")', open(REPO + '/MakefileVC', errors='replace').read(), re.M)) \
        if a.ver == '100' else {}
    root = '%s/classify_%s' % (WORK, a.ver)
    shutil.rmtree(root, ignore_errors=True)
    trees = []
    for k in range(a.jobs):
        t = '%s/%d' % (root, k)
        os.makedirs(t)
        subprocess.run('git ls-files -z Source 3rdParty/Storm/Source DiabloUI "*.h" | xargs -0 cp --parents -t ' + t,
                       shell=True, cwd=REPO, check=True)
        trees.append(t)
    best = {}                                     # function -> (bytes differing, where, count)
    codes = collections.defaultdict(dict)         # function -> {code: (where, count)}

    def one(job):
        obj, pos, n = job
        src = open('%s/Source/%s.cpp' % (REPO, obj), 'rb').read().decode('latin-1').split('\r\n')
        at = after_includes(src) if pos == 'top' else insert_point(src, [f for f in todo[obj] if best.get(f, (1,))[0]])
        if at is None:
            return job, None
        src[at:at] = ['void zzc_%d();' % i for i in range(n)]
        t = trees.pop()
        try:
            p = '%s/Source/%s.cpp' % (t, obj)
            keep = open(p, 'rb').read()
            if obj in pre:
                src[0:0] = ['#define PAD_PRE ' + re.search(r'=(\d+)', pre[obj]).group(1)]
            open(p, 'wb').write('\r\n'.join(src).encode('latin-1'))
            o = t + '/o.obj'
            fs = coff_functions(o) if compile_one(t, obj + '.cpp', o, a.ver) else None
            open(p, 'wb').write(keep)
        finally:
            trees.append(t)
        return job, fs

    for pos in ('top', 'func'):
        jobs = [(o, pos, n) for o in sorted(todo) if any(best.get(f, (1,))[0] for f in todo[o])
                for n in range(0 if pos == 'top' else 1, 32)]
        with cf.ThreadPoolExecutor(a.jobs) as ex:
            got = list(ex.map(one, jobs))
        for (o, p, n), fs in got:
            for f in todo[o]:
                if fs is None or f not in fs:
                    continue
                s = score_object_function(fs[f], pe, *where[f])
                if f not in best or s < best[f][0]:
                    best[f] = (s, p, n)
                codes[f].setdefault(fs[f][0], (p, n))
        print('%s: %d compiles, %d of %d functions reach retail' % (
            pos, len(jobs), sum(b[0] == 0 for b in best.values()), sum(map(len, todo.values()))), flush=True)
    obj_of = {f: o for o in todo for f in todo[o]}

    def judge(f):
        if best[f][0] == 0:
            return f, {'obj': obj_of[f], 'class': 'state', 'at': best[f][1:], 'diff': 0}
        r = mnemonics(pe.get(*where[f]))
        cand = []
        for code, at in codes[f].items():
            m = mnemonics(code)
            sm = difflib.SequenceMatcher(None, r, m, autojunk=False)
            d = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')
            cand.append((d, collections.Counter(r) == collections.Counter(m), at))
        d, same, at = min(cand, key=lambda c: (c[0], not c[1]))
        return f, {'obj': obj_of[f], 'class': 'order' if same or d == 0 else 'code', 'at': at, 'diff': d, 'bytes': best[f][0]}

    with cf.ThreadPoolExecutor(a.jobs) as ex:
        res = dict(ex.map(judge, sorted(best)))
    for c in ('state', 'order', 'code'):
        fs = sorted((v['diff'], v['obj'], f) for f, v in res.items() if v['class'] == c)
        print('%s: %d' % (c, len(fs)))
        for d, o, f in fs:
            print('  %-10s %-32s %3d  (%s +%d)' % (o, f, d, *res[f]['at']))
    miss = sorted(set(obj_of) - set(best))
    if miss:
        print('not found in the objects:', ' '.join(miss))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    shutil.rmtree(root, ignore_errors=True)


if __name__ == '__main__':
    main()
