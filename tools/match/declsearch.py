#!/usr/bin/env python3
"""Search the order of a function's leading local declarations (VC4.2, Diablo 1.00-1.04).

VC4.2 breaks register-allocation and operand-order ties by the order in which locals are declared. For each
function this tries swapping pairs of its leading declarations, compiling the function's file alone with VC4.2 for
every version that has the function, and keeps a swap when no version gets worse and at least one gets better
(scored as differing bytes against the retail exe, relocations masked).

    declsearch.py [--vers 100,102,103,104] [--tries 40] [--jobs 8] [--apply] FUNC...

Prints each function's score per version before and after. --apply writes the winning orders into the repository
(only the ones that reach 0 somewhere they were not 0 before). Single-file compiles agree with the full build for
about 90% of the functions; confirm every change with full builds of all four versions (build.sh, compare.py) and
check Spawn 1.00 too, which can prefer the old order (see TFit_Obj5).
"""
import argparse
import concurrent.futures as cf
import itertools
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, TOOLCHAIN, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402

DECL = re.compile(r'^\t((?:const |unsigned |signed |struct )*[A-Za-z_]\w*)\s+([^;=(){}]+);\s*(//.*)?$')


def plr_late():
    """The files MakefileVC compiles with PLR_LATE for 1.04 (PLR_LATE_104)."""
    m = re.search(r'^PLR_LATE_104 = (.*)$', open(REPO + '/MakefileVC', errors='replace').read(), re.M)
    return m.group(1).split() if m else []


def compile_one(tree, cpp, obj, ver):
    """Compile Source/<cpp> of tree alone, with MakefileVC's VC4.2 flags for ver, to obj."""
    inc = TOOLCHAIN + '/toolchain/MSDEV42/INCLUDE'
    env = dict(os.environ, WINEDEBUG='-all', WINEPATH='Z:' + (TOOLCHAIN + '/toolchain/MSDEV42/BIN').replace('/', '\\'))
    args = ['wine', TOOLCHAIN + '/toolchain/MSDEV42/BIN/CL.EXE', '/nologo', '/c', '/W3', '/O1', '/I', inc, '/I', inc,
            '/Gr', '/MT', '/D', 'NDEBUG', '/D', 'WIN32', '/D', '_WINDOWS', '/Fd' + obj + '.pdb', '/Fp' + obj + '.pch',
            '/YX', '/G5', '/Zi', '/GX', '/D__forceinline=__inline', '/D', 'VERSION=' + ver.rstrip('s')]
    if ver.endswith('s'):
        args += ['/D', 'SPAWN']
    if ver == '104' and cpp[:-4] in plr_late():
        args += ['/D', 'PLR_LATE']
    if ver == '104':     # MakefileVC builds 1.04 without the shared precompiled header
        args = [x for x in args if x != '/YX' and not x.startswith('/Fp')]
    if os.path.exists(obj):
        os.remove(obj)
    subprocess.run(args + ['/Fo' + obj, 'Source/' + cpp], cwd=tree, env=env, capture_output=True)
    return os.path.exists(obj)


def find(src, fn):
    """(lines, first declaration line, end, [(type, declarator)]) of fn's leading declarations."""
    L = src.split('\r\n')
    for i, l in enumerate(L):
        if re.match(r'^(static )?(?:[A-Za-z_][\w ]*?[\s\*]+)%s\(' % re.escape(fn), l) and not l.rstrip().endswith(';'):
            j = i
            while L[j] != '{':
                j += 1
            k, decls = j + 1, []
            while k < len(L) and DECL.match(L[k]):
                m = DECL.match(L[k])
                decls += [(m.group(1), d.strip()) for d in m.group(2).split(',')]
                k += 1
            return L, j + 1, k, decls
    return None


def render(decls):
    out = []
    for t, d in decls:
        if out and out[-1][0] == t:
            out[-1][1].append(d)
        else:
            out.append((t, [d]))
    return ['\t%s %s;' % (t, ', '.join(ds)) for t, ds in out]


def search(fn, cpp, vers, tries):
    cfgs, pes = {}, {}
    for v in vers:
        exe, cfg = retail(v)
        c = {n.split('::')[-1]: (a, z) for n, a, z in toml(cfg)}
        if fn in c:
            cfgs[v], pes[v] = c[fn], PE(exe)
    if not cfgs:
        return None
    w = '%s/decl/%s' % (WORK, fn)
    shutil.rmtree(w, ignore_errors=True)
    os.makedirs(w + '/Source')
    for d in ('Source', '3rdParty/Storm/Source', 'DiabloUI'):
        shutil.copytree(REPO + '/' + d, w + '/' + d, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns('*.obj', '*.pdb', '*.pch', '*.idb', '*.lib', '*.dll', '*.exp'))
    for f in os.listdir(REPO):
        if f.endswith('.h'):
            shutil.copy(REPO + '/' + f, w)
    p = '%s/Source/%s' % (w, cpp)
    src = open(p, 'rb').read().decode('latin-1')
    r = find(src, fn)
    if not r or len(r[3]) < 2:
        shutil.rmtree(w, ignore_errors=True)
        return {'skip': 'fewer than two leading declarations'}
    L, a, b, decls = r

    def score(order):
        open(p, 'wb').write('\r\n'.join(L[:a] + render(order) + L[b:]).encode('latin-1'))
        out = []
        for v in cfgs:
            o = '%s/o_%s.obj' % (w, v)
            f = coff_functions(o).get(fn) if compile_one(w, cpp, o, v) else None
            out.append(score_object_function(f, pes[v], *cfgs[v]) if f else 10 ** 6)
        return out

    best = list(decls)
    bs = start = score(best)
    n, improved = 1, True
    while improved and sum(bs) and n < tries:
        improved = False
        for x, y in itertools.combinations(range(len(best)), 2):
            c = list(best)
            c[x], c[y] = c[y], c[x]
            s = score(c)
            n += 1
            if all(i <= j for i, j in zip(s, bs)) and sum(s) < sum(bs):
                best, bs, improved = c, s, True
                break
            if n >= tries:
                break
    shutil.rmtree(w, ignore_errors=True)
    return {'cpp': cpp, 'vers': list(cfgs), 'start': start, 'best': bs, 'tries': n,
            'orig': render(decls), 'lines': render(best)}


def apply(fn, r):
    p = '%s/Source/%s' % (REPO, r['cpp'])
    L, a, b, decls = find(open(p, 'rb').read().decode('latin-1'), fn)
    if render(decls) != r['orig']:
        print('%s: the source changed since the search; not applied' % fn)
        return
    open(p, 'wb').write('\r\n'.join(L[:a] + r['lines'] + L[b:]).encode('latin-1'))
    print('applied', fn)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('funcs', nargs='+')
    ap.add_argument('--vers', default='100,102,103,104')
    ap.add_argument('--tries', type=int, default=40)
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()
    vers = a.vers.split(',')
    # which file defines each function: the first .cpp with its definition
    where = {}
    for f in sorted(os.listdir(REPO + '/Source')):
        if f.endswith('.cpp'):
            t = open(REPO + '/Source/' + f, 'rb').read().decode('latin-1')
            for fn in a.funcs:
                if fn not in where and re.search(r'^(static )?[A-Za-z_][\w \*]*[\s\*]%s\(' % re.escape(fn), t, re.M):
                    where[fn] = f
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        futs = {fn: ex.submit(search, fn, where[fn], vers, a.tries) for fn in a.funcs if fn in where}
        for fn, fu in futs.items():
            r = fu.result()
            if not r or 'skip' in r:
                print('%-28s %s' % (fn, r and r['skip'] or 'not in these versions'))
                continue
            print('%-28s %s %s -> %s (%d compiles)' % (fn, ','.join(r['vers']), r['start'], r['best'], r['tries']))
            if a.apply and any(b == 0 and s for s, b in zip(r['start'], r['best'])):
                apply(fn, r)
    for fn in a.funcs:
        if fn not in where:
            print('%-28s definition not found' % fn)


if __name__ == '__main__':
    main()
