#!/usr/bin/env python3
"""Tune the PAD_NAMES counts of one version: full builds with every file's count shifted by d, then the best d per
object.

    padsweep.py VER FROM TO [--jobs N] [--apply]

Builds VER (tools/match/build.sh) from a copy of this repository with all counts shifted by d for each d in
FROM..TO, scores every object (functions that match, tools/match/compare.py), and prints the best shift per object.
--apply writes those counts into the repository. Check the result with a full build afterwards: objects compiled in
one process can still affect each other a little. Takes about 30 s per build; runs N (default 8) at a time.
"""
import argparse
import collections
import concurrent.futures as cf
import json
import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import REPO, WORK  # noqa: E402
from compare import compare  # noqa: E402
import pads  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))


def run(ver, d, base):
    src, out = '%s/pad_%s/s%d' % (WORK, ver, d), '%s/pad_%s/b%d' % (WORK, ver, d)
    shutil.rmtree(src, ignore_errors=True)
    shutil.copytree(base, src, symlinks=True)
    pads.put(ver, {k: v + d for k, v in pads.get(ver, src).items()}, src)
    subprocess.run(['git', 'add', '-A'], cwd=src, capture_output=True)
    r = subprocess.run([HERE + '/build.sh', ver, out, src], capture_output=True, text=True)
    if r.returncode:
        return d, None
    res = compare(ver, out)
    per = collections.Counter(v['obj'] for v in res.values() if v)
    shutil.rmtree(src, ignore_errors=True)
    shutil.rmtree(out, ignore_errors=True)
    return d, {'match': sum(v is None for v in res.values()), 'bad_by_obj': per}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('lo', type=int)
    ap.add_argument('hi', type=int)
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args()
    base = '%s/pad_%s/base' % (WORK, a.ver)
    shutil.rmtree(base, ignore_errors=True)
    os.makedirs(base)
    subprocess.run('git ls-files -z | xargs -0 cp --parents -t %s' % base, shell=True, cwd=REPO, check=True)
    if os.path.exists(REPO + '/DiabloUI/diabloui.res'):
        shutil.copy(REPO + '/DiabloUI/diabloui.res', base + '/DiabloUI/')
    subprocess.run(['git', 'init', '-q'], cwd=base)
    subprocess.run(['git', 'add', '-A'], cwd=base)
    res = {}
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for d, r in ex.map(lambda d: run(a.ver, d, base), range(a.lo, a.hi + 1)):
            res[d] = r
            print('d=%+d %s' % (d, r['match'] if r else 'build failed'), flush=True)
    ok = {d: r for d, r in res.items() if r}
    if 0 not in ok:
        sys.exit('the unshifted build failed')
    objs = set(o for r in ok.values() for o in r['bad_by_obj']) | set(pads.get(a.ver, REPO))
    cur = pads.get(a.ver, REPO)
    pick = {}
    for o in sorted(objs):
        best = min(ok, key=lambda d: (ok[d]['bad_by_obj'].get(o, 0), abs(d)))
        if ok[best]['bad_by_obj'].get(o, 0) < ok[0]['bad_by_obj'].get(o, 0) and o in cur:
            pick[o] = (best, ok[0]['bad_by_obj'].get(o, 0), ok[best]['bad_by_obj'].get(o, 0))
    for o, (d, b0, b1) in pick.items():
        print('%-10s shift %+d: %d -> %d differing' % (o, d, b0, b1))
    if a.apply and pick:
        pads.put(a.ver, {o: cur[o] + d for o, (d, _, _) in pick.items()}, REPO)
        print('applied; check with a full build (tools/match/build.sh, compare.py)')
    json.dump({str(d): r and {'match': r['match'], 'bad_by_obj': dict(r['bad_by_obj'])} for d, r in res.items()},
              open('%s/pad_%s/result.json' % (WORK, a.ver), 'w'), indent=1)


if __name__ == '__main__':
    main()
