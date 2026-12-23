#!/usr/bin/env python3
"""Try source variants of one function in all VC4.2 versions at once (single-file compiles).

    variant.py FUNC VARIANTS.py [--vers 100,102,103,104] [--apply NAME]

VARIANTS.py defines V = {name: [(old, new), ...]}: text replacements in the file that defines FUNC (write "\\n" for
line breaks; the file's CRLF endings are handled; each old text must occur exactly once). Prints, per variant,
FUNC's differing bytes against each version's retail exe (0 = match). The repository is not touched unless --apply
names a variant. Confirm with full builds (build.sh, compare.py) before committing.
"""
import argparse
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402
from declsearch import compile_one  # noqa: E402


def defining_file(fn):
    for f in sorted(os.listdir(REPO + '/Source')):
        if f.endswith('.cpp'):
            t = open(REPO + '/Source/' + f, 'rb').read().decode('latin-1')
            if re.search(r'^(static )?[A-Za-z_][\w \*]*[\s\*]%s\(' % re.escape(fn), t, re.M):
                return f
    sys.exit('definition of %s not found' % fn)


def apply_reps(text, reps, fn=None):
    """Apply (old, new) pairs, each of which has to occur once: in the file, or else in the function fn."""
    for old, new in reps:
        old, new = old.replace('\n', '\r\n'), new.replace('\n', '\r\n')
        a, b = 0, len(text)
        if fn and text.count(old) > 1:
            m = re.search(r'^(static )?[A-Za-z_][\w \*]*[\s\*]%s\([^;{]*\{.*?^\}' % re.escape(fn), text, re.M | re.S)
            if m:
                a, b = m.span()
        if text.count(old, a, b) != 1:
            raise ValueError('%d occurrences of %r' % (text.count(old, a, b), old[:60]))
        text = text[:a] + text[a:b].replace(old, new) + text[b:]
    return text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('func')
    ap.add_argument('variants')
    ap.add_argument('--vers', default='100,102,103,104')
    ap.add_argument('--apply')
    a = ap.parse_args()
    ns = {}
    exec(open(a.variants).read(), ns)
    V = {'(current)': []}
    V.update(ns['V'])
    cpp = defining_file(a.func)
    vers = []
    for v in a.vers.split(','):
        exe, cfg = retail(v)
        c = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
        if a.func in c:
            vers.append((v, PE(exe), c[a.func]))
    w = '%s/variant/%s' % (WORK, a.func)
    shutil.rmtree(w, ignore_errors=True)
    os.makedirs(w)
    for d in ('Source', '3rdParty/Storm/Source', 'DiabloUI'):
        shutil.copytree(REPO + '/' + d, w + '/' + d, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('*.obj', '*.pdb', '*.pch', '*.idb', '*.lib', '*.dll', '*.exp'))
    for f in os.listdir(REPO):
        if f.endswith('.h'):
            shutil.copy(REPO + '/' + f, w)
    orig = open(REPO + '/Source/' + cpp, 'rb').read().decode('latin-1')
    print('%-32s %s' % (a.func + ' (' + cpp + ')', '  '.join('%6s' % v for v, _, _ in vers)))
    for name, reps in V.items():
        try:
            text = apply_reps(orig, reps, a.func)
        except ValueError as e:
            print('%-32s %s' % (name, e))
            continue
        open(w + '/Source/' + cpp, 'wb').write(text.encode('latin-1'))
        sc = []
        for v, pe, (addr, size) in vers:
            o = '%s/o_%s.obj' % (w, v)
            f = coff_functions(o).get(a.func) if compile_one(w, cpp, o, v) else None
            sc.append('%6d' % score_object_function(f, pe, addr, size) if f else ' error')
        print('%-32s %s' % (name, '  '.join(sc)), flush=True)
    if a.apply:
        open(REPO + '/Source/' + cpp, 'wb').write(apply_reps(orig, V[a.apply], a.func).encode('latin-1'))
        print('applied', a.apply)


if __name__ == '__main__':
    main()
