#!/usr/bin/env python3
"""Prove more sources right: random places for all names at once (VC4.2, Diablo 1.00-1.04).

classify.py moves one point of a file at a time. A function that uses several globals can need each of them in its own
place, so this puts a random number of unused names before every global of the headers and of the file and before every
function, compiles, and looks which functions come out as retail's. One compile tests every function of the file.

    shuffle.py VER CLASSIFY.json [--tries 60] [--jobs N] [--json FILE] [FILE.cpp...]

Takes the functions that classify.py did not prove ("order" and "code"). A function found here has the right source
(as far as its code shows: addresses are masked) and only lacks the right padding. What is left after enough tries is
where a source difference is likely; the closest variant of each is kept (--json).

    shuffle.py VER[,VER...] --variants V.py FUNC [--tries 40]

tests source ideas the same way: V.py defines V = {name: [(old, new), ...]} as for variant.py, every idea is compiled
with random placements, and its closest result per version is printed. 0 proves the idea. The closest object of each
idea and version is kept as $MATCH_WORK/best_FUNC/IDEA_VER.obj, to read what still differs.

    shuffle.py VER --guards FUNC [--tries 12]

tries every version condition (#if ... VERSION ...) inside the function the other way round for VER: finds branches
that were given to the wrong versions.
"""
import argparse
import concurrent.futures as cf
import glob
import json
import os
import random
import re
import shutil
import subprocess
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402
from declsearch import compile_one  # noqa: E402

GLOBAL = re.compile(r'^(static |const |unsigned |volatile )*[A-Za-z_]\w*[ \*]+(const )?\w+(\[[^\]]*\])*( ZERO)?( = [^{]*)?;')
FUNC = re.compile(r'^(static )?[A-Za-z_][\w \*]*[\s\*]\w+\([^;]*\)$')


def points(L, header):
    out, depth = [], 0
    for i, l in enumerate(L):
        s = l.split('//')[0].rstrip()
        if depth == 0:
            if header:
                if l.startswith('extern ') and '"C"' not in l:
                    out.append(i)
            elif (GLOBAL.match(s) and not s.startswith(('typedef', 'return', 'extern'))) \
                    or (FUNC.match(s) and i + 1 < len(L) and L[i + 1].startswith('{')):
                out.append(i)
        if not s.startswith('#'):
            depth += s.count('{') - s.count('}')
    return out


def shuffled(L, pts, rng, tag):
    out, n, pts = [], 0, set(pts)
    for i, l in enumerate(L):
        if i in pts and rng.random() < .5:
            for _ in range(rng.randrange(1, 17)):
                out.append('void zz%s%d();' % (tag, n))
                n += 1
        out.append(l)
    return out


def copy_tree(t):
    os.makedirs(t)
    subprocess.run('git ls-files -z Source 3rdParty/Storm/Source DiabloUI "*.h" | xargs -0 cp --parents -t ' + t,
                   shell=True, cwd=REPO, check=True)


def variants(a):
    from variant import apply_reps, defining_file
    fn, ns = a.classify, {'V': {}}
    cpp = defining_file(fn)
    orig = open(REPO + '/Source/' + cpp, 'rb').read().decode('latin-1')
    if a.variants:
        exec(open(a.variants).read(), ns)
    V = {'(current)': orig}
    for k, reps in ns['V'].items():
        try:
            V[k] = apply_reps(orig, reps, fn)
        except ValueError as e:
            print('%-34s %s' % (k, e))
    if a.guards:
        m = re.search(r'^(static )?[A-Za-z_][\w \*]*[\s\*]%s\([^;{]*\{.*?^\}' % re.escape(fn), orig, re.M | re.S)
        for g in re.finditer(r'^#(if|elif) (.*VERSION.*?)\r$', m.group(0), re.M):
            i = m.start() + g.start()
            V['line %d: %s' % (orig.count('\n', 0, i) + 1, g.group(2)[:22])] = '%s#%s (%s) != (VERSION == %s)%s' % (
                orig[:i], g.group(1), g.group(2), a.ver.rstrip('s'), orig[m.start() + g.end(2):])
    root = '%s/variants_%s' % (WORK, fn)
    shutil.rmtree(root, ignore_errors=True)
    trees = ['%s/%d' % (root, k) for k in range(a.jobs)]
    for t in trees:
        copy_tree(t)

    def lines(p):
        return open(p, 'rb').read().decode('latin-1').replace('\r\n', '\n').split('\n')
    heads = {os.path.basename(p): (lines(p), points(lines(p), True)) for p in glob.glob(REPO + '/Source/*.h')
             if os.path.basename(p) not in ('padpre.h', 'all.h')}
    vers = {}
    for v in a.ver.split(','):
        exe, cfg = retail(v)
        w = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
        if fn in w:
            vers[v] = (PE(exe), w[fn])
    best, lock = {}, threading.Lock()
    keep = '%s/best_%s' % (WORK, fn)  # the closest object of each idea and version
    shutil.rmtree(keep, ignore_errors=True)
    os.makedirs(keep)

    def one(job):
        k, name, v = job
        if best.get((name, v)) == 0:
            return
        t = trees.pop()
        try:
            rng = random.Random('%d/%d' % (a.seed, k))
            for j, (h, (L, pts)) in enumerate(sorted(heads.items())):
                open('%s/Source/%s' % (t, h), 'wb').write(
                    '\r\n'.join(shuffled(L, pts if k else [], rng, 'h%d_' % j)).encode('latin-1'))
            L = V[name].replace('\r\n', '\n').split('\n')
            open('%s/Source/%s' % (t, cpp), 'wb').write(
                '\r\n'.join(shuffled(L, points(L, False) if k else [], rng, 'c')).encode('latin-1'))
            for x in glob.glob(t + '/o.obj*'):
                os.remove(x)
            f = coff_functions(t + '/o.obj').get(fn) if compile_one(t, cpp, t + '/o.obj', v) else None
            s = score_object_function(f, vers[v][0], *vers[v][1]) if f else 10 ** 6
            with lock:
                if s < best.get((name, v), 10 ** 6):
                    best[name, v] = s
                    shutil.copy(t + '/o.obj', '%s/%s_%s.obj' % (keep, re.sub(r'\W+', '_', name).strip('_'), v))
        finally:
            trees.append(t)
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        list(ex.map(one, [(k, n, v) for k in range(a.tries) for n in V for v in vers]))
    shutil.rmtree(root, ignore_errors=True)
    print('%-34s %s' % (fn + ' (' + cpp + ')', ' '.join('%6s' % v for v in vers)))
    for n in V:
        print('%-34s %s' % (n, ' '.join('%6s' % ('error' if best[n, v] == 10 ** 6 else best[n, v]) for v in vers)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('classify')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--tries', type=int, default=60)
    ap.add_argument('--jobs', type=int, default=10)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--json')
    ap.add_argument('--variants')
    ap.add_argument('--guards', action='store_true')
    a = ap.parse_args()
    if a.variants or a.guards:
        return variants(a)
    info = json.load(open(a.classify))
    todo = {}
    for f, v in info.items():
        if v['class'] != 'state' and (not a.files or v['obj'] + '.cpp' in a.files):
            todo.setdefault(v['obj'], set()).add(f)
    exe, cfg = retail(a.ver)
    pe = PE(exe)
    where = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
    root = '%s/shuffle_%s_%d' % (WORK, a.ver, a.seed)
    shutil.rmtree(root, ignore_errors=True)
    trees = []
    for k in range(a.jobs):
        t = '%s/%d' % (root, k)
        os.makedirs(t)
        subprocess.run('git ls-files -z Source 3rdParty/Storm/Source DiabloUI "*.h" | xargs -0 cp --parents -t ' + t,
                       shell=True, cwd=REPO, check=True)
        trees.append(t)

    def lines(p):
        return open(p, 'rb').read().decode('latin-1').replace('\r\n', '\n').split('\n')
    heads = {}
    for p in glob.glob(REPO + '/Source/*.h'):
        L = lines(p)
        if os.path.basename(p) not in ('padpre.h', 'all.h'):
            heads[os.path.basename(p)] = (L, points(L, True))
    srcs = {}
    for o in todo:
        L = lines('%s/Source/%s.cpp' % (REPO, o))
        srcs[o] = (L, points(L, False))
    best, errors = {}, 0

    def one(job):
        o, k = job
        left = [f for f in todo[o] if best.get(f, (1,))[0]]
        if not left:
            return None
        rng = random.Random('%d/%s/%d' % (a.seed, o, k))
        t = trees.pop()
        try:
            for j, (h, (L, pts)) in enumerate(sorted(heads.items())):
                open('%s/Source/%s' % (t, h), 'wb').write('\r\n'.join(shuffled(L, pts, rng, 'h%d_' % j)).encode('latin-1'))
            L, pts = srcs[o]
            p = '%s/Source/%s.cpp' % (t, o)
            open(p, 'wb').write('\r\n'.join(shuffled(L, pts, rng, 'c')).encode('latin-1'))
            obj = t + '/o.obj'
            for x in glob.glob(obj + '*'):     # /YX would reuse the header file of the last variant
                os.remove(x)
            fs = coff_functions(obj) if compile_one(t, o + '.cpp', obj, a.ver) else None
            shutil.copy('%s/Source/%s.cpp' % (REPO, o), p)
        finally:
            trees.append(t)
        if fs is None:
            return False
        for f in left:
            if f in fs:
                s = score_object_function(fs[f], pe, *where[f])
                if f not in best or s < best[f][0]:
                    best[f] = (s, k, fs[f][0].hex(), sorted(fs[f][1]))
        return True

    jobs = [(o, k) for k in range(a.tries) for o in sorted(todo)]
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        got = list(ex.map(one, jobs))
    errors = sum(g is False for g in got)
    shutil.rmtree(root, ignore_errors=True)
    won = sorted(f for f, b in best.items() if b[0] == 0)
    rest = sorted((b[0], info[f]['obj'], f) for f, b in best.items() if b[0])
    print('%d compiles (%d failed): %d of %d functions have the right source' % (
        sum(g is True for g in got), errors, len(won), sum(map(len, todo.values()))))
    print('proved:', ' '.join(won))
    print('left (best differing bytes):')
    for s, o, f in rest:
        print('  %-10s %-32s %5d' % (o, f, s))
    if a.json:
        json.dump({f: {'obj': info[f]['obj'], 'bytes': b[0], 'try': b[1], 'code': b[2], 'rels': b[3]} for f, b in best.items()},
                  open(a.json, 'w'))


if __name__ == '__main__':
    main()
