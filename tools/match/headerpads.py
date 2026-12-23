#!/usr/bin/env python3
"""Find a header pad that makes one function match (VC4.2, Diablo 1.00-1.04): move one declaration among the names.

    headerpads.py VER FUNC [--jobs N] [--names A,B,...]

Some functions match only when one global (or function) they use is declared some names earlier or later than its
neighbours, relative to the rest, which a pad in the .cpp cannot do (MakefileVC's PAD_INV: "CheckInvPaste needs
myplr two names later than GetGoldSeed"). For every name the function uses that a header declares, this tries k
unused names right before the declaration and 32 - k right after it (k = 1..31), so only that name moves (counts work
mod 32), and compiles the function's file with exactly the build's state: every worker records the build in its own
tree, and builds everything up to the function's file again for every try: a changed header changes the precompiled
headers from the first file on (VC4.2 checks the headers' times). The pad goes under the file's PAD_ flag (shared
with the files around it: their functions are counted too), else under a new PAD_HP for the file alone. About three
minutes of one core per try: give --names and --shifts. Prints the closest tries.

To use one, put the pad in the header under a flag of its own and give the flag to the file in MakefileVC (see
PAD_INV in player.h); a flag changes the precompiled header that file leaves, so confirm with full builds of all
versions (build.sh, compare.py).
"""
import argparse
import concurrent.futures as cf
import os
import re
import shutil
import subprocess
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, REPO, WORK, coff_functions, retail, score_object_function, toml  # noqa: E402
from filepads import STATE, commands  # noqa: E402
from variant import defining_file  # noqa: E402

KEYWORDS = {'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'return', 'break', 'continue', 'default', 'sizeof',
            'int', 'char', 'void', 'BYTE', 'WORD', 'DWORD', 'BOOL', 'TRUE', 'FALSE', 'const', 'unsigned', 'static'}


def body(text, fn):
    m = re.search(r'^(static )?[A-Za-z_][\w \*]*[\s\*]%s\([^;{]*\{.*?^\}' % re.escape(fn), text, re.M | re.S)
    return m.group(0) if m else ''


def declarations(names):
    """[(header, line index, name)] of the extern globals and prototypes of names in Source/*.h."""
    out = []
    for p in sorted(os.listdir(REPO + '/Source')):
        if not p.endswith('.h') or p in ('padpre.h', 'all.h'):
            continue
        L = open(REPO + '/Source/' + p, 'rb').read().decode('latin-1').split('\r\n')
        for i, l in enumerate(L):
            if l.startswith('#') or l.startswith('//'):
                continue
            for n in names:
                if re.match(r'^(extern )?[A-Za-z_][\w \*]*[\s\*]%s\s*(\[|\(|;)' % re.escape(n), l):
                    out.append((p, i, n))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('func')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--names')
    ap.add_argument('--period', type=int, default=32)
    ap.add_argument('--flag', help='the flag to put the pads under (default: the file\'s PAD_ flag, else PAD_HP)')
    ap.add_argument('--shifts', help='k values to try, e.g. 0,1,2 (default 1..period-1)')
    a = ap.parse_args()
    ver, fn = a.ver, a.func
    cpp = defining_file(fn)
    stem = cpp[:-4]
    src = open(REPO + '/Source/' + cpp, 'rb').read().decode('latin-1')
    names = a.names.split(',') if a.names else sorted(set(re.findall(r'\b[A-Za-z_]\w*\b', body(src, fn))) - KEYWORDS)
    decls = declarations(names)
    print('%s (%s): %d declarations of %d names' % (fn, cpp, len(decls), len(names)), flush=True)
    exe, cfg = retail(ver)
    pe = PE(exe)
    where = {n.split('::')[-1]: (x, z) for n, x, z in toml(cfg)}
    env = dict(os.environ, WINEDEBUG='-all')
    root = '%s/headerpads_%s' % (WORK, ver)
    shutil.rmtree(root, ignore_errors=True)
    os.makedirs(root)

    def record(t):
        """Set up tree t; the build's compiles up to the file's last one (some are compiled twice), and the flag the
        pad goes under: the file's own PAD_ flag, else PAD_HP given to it alone."""
        cmds = commands(ver, t)
        last = max(k for k, (s, _) in enumerate(cmds) if s == stem)
        cmds = cmds[:last + 1]
        argv = cmds[-1][1]
        own = [x for x in argv if x.startswith('PAD_') and '=' not in x]
        if a.flag:
            own = [a.flag]
        if not own:
            k = argv.index(argv[-1])
            cmds[-1] = (stem, argv[:k] + ['/D', 'PAD_HP'] + argv[k:])
            own = ['PAD_HP']
        return cmds, own[-1]
    trees = ['%s/t%03d' % (root, k) for k in range(a.jobs)]
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        argvs = dict(zip(trees, ex.map(record, trees)))
    lock = threading.Lock()
    cmds, flag = argvs[trees[0]]
    print('pads under %s; scoring %s' % (flag, ' '.join(sorted({s for s, x in cmds if flag in x}))), flush=True)

    def run(job):
        """Compile with names inserted (header, {line index: [lines before it]}); (FUNC bytes, file matches)."""
        h, ins = job
        with lock:
            t = trees.pop()
        try:
            hp = '%s/Source/%s' % (t, h)
            keep = open(hp, 'rb').read() if h else None
            cmds, flag = argvs[t]
            if h:
                L = keep.decode('latin-1').split('\r\n')
                for i in sorted(ins, reverse=True):
                    L[i:i] = ['#ifdef ' + flag] + ins[i] + ['#endif']
                open(hp, 'wb').write('\r\n'.join(L).encode('latin-1'))
            for f in STATE:     # the whole build again: a changed header changes the precompiled headers before
                if os.path.exists(t + '/' + f):
                    os.remove(t + '/' + f)
            fs = {}
            for s, argv in cmds:
                obj = '%s/Source/%s.obj' % (t, s)
                if os.path.exists(obj):
                    os.remove(obj)
                subprocess.run(argv, cwd=t, env=env, capture_output=True)
                if not os.path.exists(obj):
                    return None
                if flag in argv:
                    fs.update(coff_functions(obj))
            if h:
                open(hp, 'wb').write(keep)
            return (score_object_function(fs[fn], pe, *where[fn]) if fn in fs else None,
                    sum(1 for f, c in fs.items() if f in where and score_object_function(c, pe, *where[f]) == 0))
        finally:
            with lock:
                trees.append(t)

    def pad(n, tag):
        return ['void zzhp%s_%d();' % (tag, x) for x in range(n)]
    base = run((None, {}))
    print('now: %s bytes, %d functions of these files match' % base, flush=True)
    jobs, what = [], []
    for h, i, n in decls:
        for k in [int(x) for x in a.shifts.split(',')] if a.shifts else range(1, a.period):
            jobs.append((h, {i: pad(k, 'a'), i + 1: pad(a.period - k, 'b')}))
            what.append('%s: %s %d later' % (h, n, k))
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        res = list(ex.map(run, jobs))
    best = sorted((r[0], -r[1], w) for r, w in zip(res, what) if r and r[0] is not None)
    for b, c, w in best[:15]:
        print('%-44s %s=%d, files %d' % (w, fn, b, -c))
    shutil.rmtree(root, ignore_errors=True)


if __name__ == '__main__':
    main()
