#!/usr/bin/env python3
"""Compare a build with the retail executable function by function, the way the CI's accuracy job scores it
(instructions with absolute addresses and jump/call targets masked).

    compare.py VER BUILDDIR [--list] [--json FILE] [--base OTHERBUILDDIR]

BUILDDIR holds Diablo.exe and Diablo.map (tools/match/build.sh makes both). --list prints each differing function
with its object, the number of differing instructions and whether its size matches retail's ("same size" differences
are usually register or operand order; a size difference is a real code difference). --base prints which functions
the build fixes and breaks compared with another build of the same version.
"""
import argparse
import bisect
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import code_symbols, function, listing, retail, toml  # noqa: E402


def compare(ver, build):
    exe, cfg = retail(ver)
    ours, theirs = listing(build + '/Diablo.exe'), listing(exe)
    syms = code_symbols(build + '/Diablo.map')
    starts = sorted(a for a, _ in syms.values())
    res = {}
    for name, addr, size in toml(cfg):
        key = name.split('::')[-1]
        if key not in syms:
            continue
        oa, obj = syms[key]
        r, o = function(theirs, addr, size, exe), function(ours, oa, size, build + '/Diablo.exe')
        if r == o:
            res[name] = None
            continue
        j = bisect.bisect_right(starts, oa)
        our_size = starts[j] - oa if j < len(starts) else size
        nd = sum(1 for x, y in zip(r, o) if x != y) + abs(len(r) - len(o))
        res[name] = {'obj': obj, 'instructions': nd, 'same_size': our_size == size}
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('build')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--base')
    a = ap.parse_args()
    res = compare(a.ver, a.build)
    bad = {k: v for k, v in res.items() if v}
    print('%s: %d of %d functions match (%d differ: %d same size, %d size differs)' % (
        a.ver, len(res) - len(bad), len(res), len(bad), sum(v['same_size'] for v in bad.values()),
        sum(not v['same_size'] for v in bad.values())))
    if a.list:
        for k, v in sorted(bad.items(), key=lambda x: (x[1]['obj'], x[0])):
            print('  %-12s %-32s %4d %s' % (v['obj'], k, v['instructions'], 'same size' if v['same_size'] else 'size differs'))
    if a.base:
        old = {k for k, v in compare(a.ver, a.base).items() if v}
        print('fixed:', ' '.join(sorted(old - set(bad))))
        print('broken:', ' '.join(sorted(set(bad) - old)))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
