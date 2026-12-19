#!/usr/bin/env python3
"""Check a build's global variables against the retail layout (VC4.2 versions: they keep .reloc).

    globals.py VER BUILDDIR [--base OTHERBUILDDIR] [--wrong]

Every data address that a matching function uses is paired with the address the retail function uses there. Two
neighbouring retail globals are "in place" when our build keeps the same distance between them. --wrong lists the
pairs that are not, with the nearest symbol of our map and the objects that use them: a gap at an object boundary
means link order, inside an object a missing/extra variable or another .bss order (names, initialisers).
--base compares the count with another build of the same version.
"""
import argparse
import bisect
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, code_symbols, data_symbols, retail, toml  # noqa: E402


def same_function(o, oa, r, ra, size):
    i = 0
    while i < size:
        a, b = oa + i in o.rel, ra + i in r.rel
        if a and b:
            i += 4
            continue
        if a != b:
            return False
        x, y = o.get(oa + i, 1), r.get(ra + i, 1)
        if x != y:
            # rel32 of a call/jmp: the code around it decides
            if i >= 1 and o.get(oa + i - 1, 1) in (b'\xe8', b'\xe9') and o.get(oa + i - 1, 1) == r.get(ra + i - 1, 1):
                i += 4
                continue
            return False
        i += 1
    return True


def pairs(ver, build):
    exe, cfg = retail(ver)
    R, O = PE(exe), PE(build + '/Diablo.exe')
    rd, od = R.section('.data'), O.section('.data')
    syms = code_symbols(build + '/Diablo.map')
    m = collections.defaultdict(collections.Counter)
    users = collections.defaultdict(collections.Counter)
    for name, addr, size in toml(cfg):
        key = name.split('::')[-1]
        if key not in syms:
            continue
        oa, obj = syms[key]
        if not same_function(O, oa, R, addr, size):
            continue
        for i in range(size):
            if addr + i in R.rel and oa + i in O.rel:
                vr = struct.unpack('<I', R.get(addr + i, 4))[0]
                vo = struct.unpack('<I', O.get(oa + i, 4))[0]
                if rd[0] <= vr < rd[0] + rd[1] and od[0] <= vo < od[0] + od[1]:
                    m[vr][vo] += 1
                    users[vr][obj] += 1
    bss = rd[0] + rd[2]
    return {r: c.most_common(1)[0][0] for r, c in m.items()}, users, bss


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ver')
    ap.add_argument('build')
    ap.add_argument('--base')
    ap.add_argument('--wrong', action='store_true')
    a = ap.parse_args()
    A, users, bss = pairs(a.ver, a.build)
    B = pairs(a.ver, a.base)[0] if a.base else None
    common = sorted(set(A) & set(B)) if B else sorted(A)
    for label, sel in (('initialised', [r for r in common if r < bss]), ('uninitialised', [r for r in common if r >= bss])):
        p = list(zip(sel, sel[1:]))
        ok = sum(A[y] - A[x] == y - x for x, y in p)
        line = '%-13s globals in place: %d/%d' % (label, ok, len(p))
        if B:
            ob = sum(B[y] - B[x] == y - x for x, y in p)
            line += ' (base %d/%d)' % (ob, len(p))
        print(line)
    if a.wrong:
        ds = data_symbols(a.build + '/Diablo.map')
        keys = [x[0] for x in ds]

        def near(v):
            j = bisect.bisect_right(keys, v) - 1
            return '%s+%x[%s]' % (ds[j][1].lstrip('?_').split('@@')[0], v - ds[j][0], ds[j][2]) if j >= 0 else hex(v)
        c = [r for r in sorted(A) if r >= bss]
        for x, y in zip(c, c[1:]):
            if A[y] - A[x] != y - x:
                print('  %06x +%-5x ours %+7x  %s -> %s  {%s}' % (x, y - x, A[y] - A[x], near(A[x]), near(A[y]), ','.join(users[y])))


if __name__ == '__main__':
    main()
