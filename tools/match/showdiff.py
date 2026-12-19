#!/usr/bin/env python3
"""Show how functions differ from retail once the compiler-state noise is tuned away.

    showdiff.py VER CLASSIFY.json FUNC... [--context N]

CLASSIFY.json is what classify.py --json wrote for VER. Each function's file is compiled alone with the number of
unused names that came closest, and the function is compared with retail: relocated addresses as "A", jump targets as
"T", "-" lines are retail's, "+" lines ours. Nothing in the repository is changed.
"""
import argparse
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
from common import PE, REPO, WORK, coff_functions, retail, toml  # noqa: E402
from classify import after_includes, insert_point  # noqa: E402
from declsearch import compile_one  # noqa: E402


def disassemble(code, rels):
    b = bytearray(code)
    for r in rels:
        b[r:r + 4] = b'\x44\x33\x22\x11'
    with tempfile.NamedTemporaryFile(suffix='.bin') as f:
        f.write(b)
        f.flush()
        out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '--no-show-raw-insn', f.name],
                             capture_output=True, text=True).stdout
    r = []
    for m in re.finditer(r'^\s*[0-9a-f]+:\t(.*)$', out, re.M):
        t = re.sub(r'^(j\w+|call|loop\w*)\s+0x[0-9a-f]+$', r'\1 T', m.group(1).strip())
        r.append(re.sub(r'(ds:)?0x11223344', 'A', re.sub(r'\s+', ' ', t)))
    return r


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('json')
    ap.add_argument('funcs', nargs='+')
    ap.add_argument('--context', type=int, default=2)
    a = ap.parse_args()
    info = json.load(open(a.json))
    exe, cfg = retail(a.ver)
    pe = PE(exe)
    where = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
    mk = open(REPO + '/MakefileVC', errors='replace').read()
    pre = dict(re.findall(r'^PADPRE_(\w+) = /D "PAD_PRE=(\d+)"', mk, re.M)) if a.ver == '100' else {}
    open_ = {}
    for f, v in info.items():
        open_.setdefault(v['obj'], []).append(f)

    def one(fn):
        v = info[fn]
        obj, (pos, n) = v['obj'], v['at']
        t = tempfile.mkdtemp(dir=WORK)
        try:
            subprocess.run('git ls-files -z Source 3rdParty/Storm/Source DiabloUI "*.h" | xargs -0 cp --parents -t ' + t,
                           shell=True, cwd=REPO, check=True)
            L = open('%s/Source/%s.cpp' % (REPO, obj), 'rb').read().decode('latin-1').split('\r\n')
            at = after_includes(L) if pos == 'top' else insert_point(L, [f for f in open_[obj] if info[f]['class'] != 'state'])
            L[at:at] = ['void zzc_%d();' % i for i in range(n)]
            if obj in pre:
                L[0:0] = ['#define PAD_PRE ' + pre[obj]]
            open('%s/Source/%s.cpp' % (t, obj), 'wb').write('\r\n'.join(L).encode('latin-1'))
            compile_one(t, obj + '.cpp', t + '/o.obj', a.ver)
            code, rels = coff_functions(t + '/o.obj')[fn]
        finally:
            shutil.rmtree(t, ignore_errors=True)
        addr, size = where[fn]
        r = disassemble(pe.get(addr, size), {i for i in range(size) if addr + i in pe.rel})
        o = [x for x in disassemble(code, rels)]
        o = [re.sub(r'^call A$', 'call T', x) for x in o]
        d = difflib.unified_diff(r, o, 'retail', 'ours', lineterm='', n=a.context)
        return '######## %s (%s, %s)\n%s' % (fn, obj, v['class'], '\n'.join(list(d)[2:]))

    os.makedirs(WORK, exist_ok=True)
    for f in a.funcs:
        if f not in info:
            print('######## %s: not in %s (it matches, or the name is wrong)' % (f, a.json))
    with cf.ThreadPoolExecutor(8) as ex:
        for s in ex.map(one, [f for f in a.funcs if f in info]):
            print(s)


if __name__ == '__main__':
    main()
