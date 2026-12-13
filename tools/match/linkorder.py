#!/usr/bin/env python3
"""Read the order in which a retail exe linked its objects.

    linkorder.py VER BUILDDIR

Prints the objects in the order of retail's code (from the comparer config, with each function's object taken from
our link map), then the initialised data of the objects in retail's order (data used by matching functions). Objects
without code (itemdat, monstdat, misdat, objdat, spelldat, textdat) only show up in the data. The result goes into
MakefileVC as OBJS_<version> (see OBJS_100, OBJS_104).
"""
import bisect
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import PE, code_symbols, data_symbols, retail, toml  # noqa: E402
from globals import same_function  # noqa: E402


def runs(seq):
    out = []
    for _, o in seq:
        if out and out[-1][0] == o:
            out[-1][1] += 1
        else:
            out.append([o, 1])
    return ' '.join('%s:%d' % tuple(x) for x in out)


def main():
    ver, build = sys.argv[1:3]
    exe, cfg = retail(ver)
    R, O = PE(exe), PE(build + '/Diablo.exe')
    syms = code_symbols(build + '/Diablo.map')
    T = toml(cfg)
    print('code:', runs(sorted((a, syms.get(n.split('::')[-1], (0, '?'))[1]) for n, a, z in T)))
    ds = data_symbols(build + '/Diablo.map')
    keys = [x[0] for x in ds]
    m = collections.defaultdict(collections.Counter)
    for name, addr, size in T:
        key = name.split('::')[-1]
        if key not in syms or not same_function(O, syms[key][0], R, addr, size):
            continue
        oa = syms[key][0]
        for i in range(size):
            if addr + i in R.rel and oa + i in O.rel:
                vr = struct.unpack('<I', R.get(addr + i, 4))[0]
                vo = struct.unpack('<I', O.get(oa + i, 4))[0]
                j = bisect.bisect_right(keys, vo) - 1
                if j >= 0 and vo - ds[j][0] < 0x80000 and 'libc' not in ds[j][2] and '.dll' not in ds[j][2].lower():
                    m[vr][ds[j][2]] += 1
    for sec in ('.rdata', '.data'):
        s = R.section(sec)
        if not s:
            continue
        end = s[0] + (s[2] if sec == '.data' else s[1])
        print(sec + ' (initialised):', runs((v, m[v].most_common(1)[0][0]) for v in sorted(m) if s[0] <= v < end))


if __name__ == '__main__':
    main()
