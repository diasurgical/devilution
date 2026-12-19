#!/usr/bin/env python3
"""Read and set the PAD_NAMES counts (defs.h) of one version.

    pads.py get VER [SRCDIR]                 print {file: count} for VER
    pads.py set VER JSON [SRCDIR]            set counts, JSON {file: count}
    pads.py shift VER D [SRCDIR]             add D to every file's count (negative clamps to 0)

Only the first PAD_NAMES block of a file is touched (some files have more, before particular functions). An existing
"#if/#elif VERSION == VER" branch is changed in place, otherwise one is added before the block's #endif (or a new block
after the file's includes). If a broader condition (e.g. VERSION < 105) already applies to VER, the tool stops rather
than guess. Files keep their CRLF line endings.
"""
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import REPO  # noqa: E402


def ev(cond, ver):
    spawn = ver.endswith('s')
    e = re.sub(r'defined\(HELLFIRE\)', '0', cond)
    e = re.sub(r'defined\(SPAWN\)', '1' if spawn else '0', e)
    e = re.sub(r'\bHELLFIRE_VERSION\b', '0', e)
    e = re.sub(r'\bVERSION\b', ver.rstrip('s'), e)
    e = e.replace('&&', ' and ').replace('||', ' or ')
    e = re.sub(r'!(?!=)', ' not ', e)
    return bool(eval(e))


def block(L, ver):
    """(index of the #if, index of the branch applying to ver or None, its count)"""
    i = next((i for i, l in enumerate(L) if l.startswith('PAD_NAMES(')), None)
    if i is None:
        return None, None, 0
    j = i - 1
    while not L[j].startswith('#if'):
        j -= 1
    k = j
    while not L[k].startswith('#endif'):
        m = re.match(r'#(?:if|elif)\s+(.*)', L[k])
        if m and L[k + 1].startswith('PAD_NAMES(') and ev(m.group(1), ver):
            return j, k, int(''.join(x.strip() for x in L[k + 1][10:-1].split(',')[1:]), 16)
        k += 1
    return j, None, 0


def files(src):
    for p in sorted(glob.glob(src + '/Source/*.cpp')):
        stem = os.path.basename(p)[:-4]
        if stem not in ('_asm', '_render', 'render'):
            yield stem, p


def read(p):
    return open(p, 'rb').read().decode('latin-1').split('\r\n')


def get(ver, src):
    return {stem: block(read(p), ver)[2] for stem, p in files(src)}


def put(ver, vals, src):
    v = ver.rstrip('s')
    for stem, p in files(src):
        if stem not in vals:
            continue
        L = read(p)
        j, k, old = block(L, ver)
        new = max(0, vals[stem])
        if new == old:
            continue
        digits = ', '.join('%04x' % new)
        if j is None:
            k = next(i for i, l in enumerate(L) if l.startswith('#include') and ('all.h' in l or 'types.h' in l))
            while L[k + 1].startswith('#include'):
                k += 1
            L[k + 1:k + 1] = ['', '#if VERSION == %s' % v, 'PAD_NAMES(%s, %s)' % (stem, digits), '#endif']
        elif k is not None:
            if not re.fullmatch(r'#(?:if|elif) VERSION == %s' % v, L[k].strip()):
                sys.exit('%s: the branch "%s" also applies to %s; split it by hand' % (stem, L[k], ver))
            ident = L[k + 1][10:].split(',')[0]
            L[k + 1] = 'PAD_NAMES(%s, %s)' % (ident, digits)
        else:
            ident = next(l for l in L if l.startswith('PAD_NAMES('))[10:].split(',')[0]
            e = j
            while not L[e].startswith('#endif'):
                e += 1
            L[e:e] = ['#elif VERSION == %s' % v, 'PAD_NAMES(%s, %s)' % (ident, digits)]
        open(p, 'wb').write('\r\n'.join(L).encode('latin-1'))


def main():
    cmd, ver = sys.argv[1:3]
    if cmd == 'get':
        print(json.dumps(get(ver, sys.argv[3] if len(sys.argv) > 3 else REPO)))
    elif cmd == 'set':
        put(ver, json.loads(sys.argv[3]), sys.argv[4] if len(sys.argv) > 4 else REPO)
    elif cmd == 'shift':
        src = sys.argv[4] if len(sys.argv) > 4 else REPO
        put(ver, {k: v + int(sys.argv[3]) for k, v in get(ver, src).items()}, src)


if __name__ == '__main__':
    main()
