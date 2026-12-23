#!/usr/bin/env python3
"""Place the PAD_NAMES of one version automatically, function by function (VC4.2, Diablo 1.00-1.04).

    filepads.py VER [FILE...] [--rounds 2] [--jobs N] [--apply]

Run this after source changes instead of tuning pads by hand. VC4.2's code for a function depends on the number of
names declared before it, mod 32. For every file this
 1. compiles it with 0..31 more names at its top, which shows the counts each function matches retail with,
 2. finds the fewest places to add names so that the most functions get a count they match with (dynamic programming;
    changing the count of an existing PAD_NAMES is free),
 3. compiles the result and keeps it if more functions match, then repeats from there.
--apply writes the pads into the repository. Functions left over need another order of names or have a source
difference: classify.py and shuffle.py.

Files are compiled alone with the build's own commands, with the Diablo.pch and vc40.pdb the build left before them:
versions other than 1.04 reuse the precompiled header from file to file, and VC4.2 generates other code with it. It
takes the header only at the path it was made at (elsewhere it silently makes a new one), so every worker records the
build in its own tree and compiles there; that gives exactly the build's code. A file's pads do not change the header
the next files get (the pads come after its #includes), but a change in the lines right after them can: confirm with
build.sh and compare.py.
"""
import argparse
import concurrent.futures as cf
import os
import re
import shlex
import shutil
import subprocess
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402
from pads import ev  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
STATE = ('Diablo.pch', 'vc40.pdb')
DEF = re.compile(r'^(?:static |inline |__forceinline )*[A-Za-z_][\w \*]*[\s\*](\w+)\([^;]*\)\s*$')


def commands(ver, root):
    """The build's compiler calls, one per file, in order: [(stem, argv)]."""
    subprocess.run([HERE + '/build.sh', ver, root, REPO, '-n', 'main_files'], check=True)
    out = []
    for line in open(root + '/build.log', errors='replace'):
        for part in line.split('&&'):
            if 'CL.EXE' not in part:
                continue
            argv = shlex.split(part)
            src = [a for a in argv if a.endswith('.cpp')]
            base = [a for a in argv if not a.endswith('.cpp')]
            out += [(os.path.basename(s)[:-4], base + [s]) for s in src]
    return out


def active(L, ver):
    """For every line, whether the preprocessor keeps it for ver (conditions it cannot judge count as kept)."""
    out, st = [], []
    for l in L:
        m = re.match(r'\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)', l)
        if m:
            k, c = m.group(1), m.group(2).split('//')[0].strip()
            if k in ('ifdef', 'ifndef'):
                c = ('' if k == 'ifdef' else '!') + 'defined(%s)' % c
            if k in ('if', 'ifdef', 'ifndef', 'elif'):
                try:
                    v = ev(c, ver)
                except Exception:
                    v = 'defined(USE_ASM)' not in c or '!' in c
            if k in ('if', 'ifdef', 'ifndef'):
                st.append([v, v])
            elif k == 'elif':
                st[-1] = [v and not st[-1][1], st[-1][1] or v]
            elif k == 'else':
                st[-1] = [not st[-1][1], True]
            else:
                st.pop()
            out.append(False)
        else:
            out.append(all(s[0] for s in st))
    return out


def count(l):
    return int(''.join(x.strip() for x in l[l.index('(') + 1:l.rindex(')')].split(',')[1:]), 16)


def digits(n):
    return ', '.join('%04x' % n)


def layout(L, ver):
    """(line after which names at the top go, {active pad line}, [(definition line, function)])"""
    act = active(L, ver)
    pads = [i for i, l in enumerate(L) if act[i] and l.startswith('PAD_NAMES(')]
    inc = next(i for i, l in enumerate(L) if l.startswith('#include') and ('all.h' in l or 'types.h' in l))
    while L[inc + 1].startswith('#include'):
        inc += 1
    funcs = []
    for i, l in enumerate(L):
        m = DEF.match(l)
        if m and act[i] and any(x.startswith('{') for x in L[i + 1:i + 3]):
            funcs.append((i, m.group(1)))
    top = pads[0] if pads and (not funcs or pads[0] < funcs[0][0]) else inc
    return top, pads, funcs


def above(L, i):
    """Line where a pad block before the function defined at line i goes: before its comment."""
    if i and L[i - 1].rstrip().endswith('*/'):
        i -= 1
        while not L[i].lstrip().startswith('/*'):
            i -= 1
    while i and L[i - 1].startswith('//'):
        i -= 1
    return i


def solve(funcs, good, free):
    """Choose a shift (0..31) for each function: most matches, then fewest changes at places that are not free."""
    INF = 10 ** 9
    cost, back = [0] + [INF] * 31, []
    for i, f in enumerate(funcs):
        g = good.get(f)
        ch = 0 if i in free else 1
        m = min(cost)
        k = cost.index(m)
        new, b = [], []
        for s in range(32):
            c, p = (cost[s], s) if cost[s] <= m + ch else (m + ch, k)
            new.append(c + (1000 if g and s not in g else 0))
            b.append(p)
        cost = new
        back.append(b)
    s = cost.index(min(cost))
    out = []
    for b in reversed(back):
        out.append(s)
        s = b[s]
    return out[::-1]


def place(L, ver, stem, funcs, shifts, pads, top):
    """Write the shifts into the source lines."""
    v = ver.rstrip('s')
    cond = 'defined(SPAWN) && VERSION == ' + v if ver.endswith('s') else \
        '!defined(SPAWN) && VERSION == 100' if v == '100' else 'VERSION == ' + v
    edits, cur, lo = [], 0, -1
    for (i, f), s in zip(funcs, shifts):
        d, cur = (s - cur) % 32, s
        here = [p for p in pads if lo < p < i]
        first, lo = lo == -1, i
        if not d:
            continue
        if here:
            p = here[0]
            old = count(L[p])
            n = old + (d if d <= 16 or old + d - 32 < 0 else d - 32)
            edits.append((p, p + 1, ['%s, %s)' % (L[p].split(',')[0], digits(n))]))
            continue
        ident = stem if first else '%s_%s' % (stem, f)
        line = 'PAD_NAMES(%s, %s)' % (ident, digits(d))
        old = next((k for k, l in enumerate(L) if l.startswith('PAD_NAMES(%s,' % ident)), None)
        if old is not None:
            while not L[old].startswith('#endif'):
                old += 1
            edits.append((old, old, ['#elif ' + cond, line]))
        else:
            at = top + 1 if first else above(L, i)
            edits.append((at, at, ([''] if first else []) + ['#if ' + cond, line, '#endif']))
    L = list(L)
    for a, b, new in sorted(edits, reverse=True):
        L[a:b] = new
    return L, len(edits)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--rounds', type=int, default=2)
    ap.add_argument('--jobs', type=int, default=12)
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()
    ver = a.ver
    exe, cfg = retail(ver)
    pe = PE(exe)
    where = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
    env = dict(os.environ, WINEDEBUG='-all')
    root = '%s/filepads_%s' % (WORK, ver)
    shutil.rmtree(root, ignore_errors=True)
    os.makedirs(root)

    def record(t):
        """Build in tree t, keeping the state before each file to tune: {stem: (snapshot dir, argv)}."""
        out = {}
        for k, (stem, argv) in enumerate(commands(ver, t)):
            snap = '%s/snap%d' % (t, k)
            if not a.files or stem in a.files:
                os.makedirs(snap)
                for f in STATE:
                    if os.path.exists(t + '/' + f):
                        shutil.copy2(t + '/' + f, snap)
            subprocess.run(argv, cwd=t, env=env, capture_output=True)
            out[stem] = (snap, argv)
        return out
    trees = ['%s/t%03d' % (root, k) for k in range(a.jobs)]
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        lasts = dict(zip(trees, ex.map(record, trees)))
    last = lasts[trees[0]]
    print('build state recorded (%d calls, %d trees)' % (len(last), len(trees)), flush=True)
    lock = threading.Lock()
    pool = cf.ThreadPoolExecutor(a.jobs)

    def matched(stem, L):
        """The functions of the file that match with source lines L (None: it did not compile)."""
        with lock:
            t = trees.pop()
        try:
            src, obj = '%s/Source/%s.cpp' % (t, stem), '%s/Source/%s.obj' % (t, stem)
            keep = open(src, 'rb').read()
            for f in STATE:
                if os.path.exists(t + '/' + f):
                    os.remove(t + '/' + f)
                if os.path.exists(lasts[t][stem][0] + '/' + f):
                    shutil.copy2(lasts[t][stem][0] + '/' + f, t)
            if os.path.exists(obj):
                os.remove(obj)
            open(src, 'wb').write('\r\n'.join(L).encode('latin-1'))
            subprocess.run(lasts[t][stem][1], cwd=t, env=env, capture_output=True)
            open(src, 'wb').write(keep)
            if not os.path.exists(obj):
                return None
            fs = coff_functions(obj)
            return {f for f, c in fs.items() if f in where and score_object_function(c, pe, *where[f]) == 0}, \
                {f for f in fs if f in where}
        finally:
            with lock:
                trees.append(t)

    def tune(stem):
        L = open('%s/Source/%s.cpp' % (REPO, stem), 'rb').read().decode('latin-1').split('\r\n')
        base, text = None, L
        for r in range(a.rounds):
            top, pads, funcs = layout(text, ver)
            runs = list(pool.map(lambda s: matched(stem, text[:top + 1] + [' '.join('void zzs%d();' % x for x in range(s))]
                                                   + text[top + 1:]), range(32)))
            if runs[0] is None:
                return stem, None
            if base is None:
                base = now = len(runs[0][0])
                total = len(runs[0][1])
            good = {}
            for s, x in enumerate(runs):
                for f in x[0] if x else ():
                    good.setdefault(f, set()).add(s)
            free, lo = set(), -1
            for k, (i, f) in enumerate(funcs):
                if k == 0 or any(lo < p < i for p in pads):
                    free.add(k)
                lo = i
            shifts = solve([f for _, f in funcs], good, free)
            new, n = place(text, ver, stem, funcs, shifts, pads, top)
            got = pool.submit(matched, stem, new).result() if n else None
            if not got or len(got[0]) <= now:
                break
            text, now = new, len(got[0])
        return stem, (base, now, total, len(layout(text, ver)[1]) - len(layout(L, ver)[1]), text if now > base else None)
    stems = [s for s in last if s not in ('_asm', '_render', 'render') and (not a.files or s in a.files)]
    b = n = z = p = 0
    with cf.ThreadPoolExecutor(6) as ex:
        for stem, r in ex.map(tune, stems):
            if r is None:
                print('%-10s did not compile' % stem)
                continue
            b, n, z, p = b + r[0], n + r[1], z + r[2], p + r[3]
            if r[4]:
                print('%-10s %4d -> %4d of %4d, %d new pads' % (stem, r[0], r[1], r[2], r[3]), flush=True)
                if a.apply:
                    open('%s/Source/%s.cpp' % (REPO, stem), 'wb').write('\r\n'.join(r[4]).encode('latin-1'))
    print('%s: %d -> %d of %d functions, %d new pads' % (ver, b, n, z, p))
    shutil.rmtree(root, ignore_errors=True)


if __name__ == '__main__':
    main()
