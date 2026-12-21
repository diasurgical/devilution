"""Shared helpers for the matching tools: paths, the retail executables, PE and COFF parsing, comparer configs and
link maps.

Paths come from the environment:
    TOOLCHAIN   the riivaaja bundle (toolchain/ and golden/ below it), default ~/Downloads/toolchain
    MATCH_WORK  scratch directory for builds and searches, default /tmp/devilution-match

Versions are named as MakefileVC takes them, with an "s" for Spawn: 100, 100s, 102, 103, 104, 105, 107, 108, 108s,
109, 109b, 109s, 109bs.
"""
import bisect
import os
import re
import struct
import subprocess

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLCHAIN = os.path.expanduser(os.environ.get('TOOLCHAIN', '~/Downloads/toolchain'))
WORK = os.environ.get('MATCH_WORK', '/tmp/devilution-match')
VC42 = ('100', '102', '103', '104')


def retail(ver):
    """(retail exe, comparer config) of a version."""
    spawn = ver.endswith('s')
    v = ver.rstrip('s')
    dotted = '%s.%s' % (v[0], v[1:])
    exe = '%s/golden/retail/%s-%s.exe' % (TOOLCHAIN, 'spawn' if spawn else 'diablo', dotted)
    if v.startswith('109'):
        cfg = 'spawn.toml' if spawn else 'diablo.toml'
    else:
        cfg = '%s-%s.toml' % ('spawn' if spawn else 'diablo', dotted)
    return exe, '%s/comparer-config/%s' % (REPO, cfg)


class PE:
    """A PE image: sections, image base and the set of relocated addresses (VC4.2 builds keep .reloc)."""

    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 60)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        self.sec = [struct.unpack_from('<8sIIII', d, o + 40 * i) for i in range(n)]
        self.rel = set()
        rva, size = struct.unpack_from('<II', d, pe + 24 + 96 + 5 * 8)
        if rva:
            p = self.off(rva + self.base)
            e = p + size
            while p < e:
                page, bs = struct.unpack_from('<II', d, p)
                if not bs:
                    break
                for k in range((bs - 8) // 2):
                    v = struct.unpack_from('<H', d, p + 8 + 2 * k)[0]
                    if v >> 12 == 3:
                        self.rel.add(self.base + page + (v & 0xFFF))
                p += bs

    def off(self, va):
        for _, vs, v, rs, ro in self.sec:
            if v <= va - self.base < v + max(vs, rs):
                return va - self.base - v + ro
        return None

    def get(self, va, n):
        o = self.off(va)
        return self.d[o:o + n]

    def section(self, name):
        """(start va, virtual size, raw size) of a section."""
        for nm, vs, v, rs, ro in self.sec:
            if nm.rstrip(b'\0').decode() == name:
                return self.base + v, vs, rs
        return None


def toml(path):
    """[(name, address, size)] of a comparer config."""
    t = open(path).read()
    return [(n, int(a, 16), int(z, 0)) for n, a, z in
            re.findall(r'name\s*=\s*"([^"]+)"\s*\n\s*addr\s*=\s*(0x[0-9a-fA-F]+)\s*\n\s*size\s*=\s*(\S+)', t)]


def plain(raw):
    """The plain name of a decorated symbol (?Name@@..., @Name@n, _Name@n, _Name)."""
    m = re.match(r'\?([A-Za-z_0-9]+)@@', raw) or re.match(r'[_@]?([A-Za-z_0-9]+)(@\d+)?$', raw)
    return m.group(1) if m else None


def code_symbols(mapfile):
    """{plain name: (address, object)} of the functions in a link map (Diablo.map, MAP=1)."""
    out = {}
    for line in open(mapfile, errors='replace'):
        m = re.match(r'\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(\S+)', line)
        if m:
            n = plain(m.group(1))
            if n and n not in out:
                out[n] = (int(m.group(2), 16), m.group(3).replace('.obj', ''))
    return out


def data_symbols(mapfile):
    """Sorted [(address, name, object)] of the data symbols in a link map (no string literals)."""
    out = []
    for line in open(mapfile, errors='replace'):
        m = re.match(r'\s*000[23]:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+(\S+)', line)
        if m and not m.group(1).startswith('??_C'):
            out.append((int(m.group(2), 16), m.group(1), m.group(3).replace('.obj', '')))
    return sorted(set(out))


_ADDR = re.compile(r'0x[4-7][0-9a-f]{5}\b')


def listing(exe, start=None, stop=None):
    """(addresses, instructions) of an exe's .text, with absolute addresses and jump/call targets masked, as the
    CI's accuracy job compares them."""
    rng = ['--start-address=%#x' % start, '--stop-address=%#x' % stop] if start is not None else []
    out = subprocess.run(['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', '-j', '.text'] + rng + [exe],
                         capture_output=True, text=True).stdout
    ad, ins = [], []
    for line in out.split('\n'):
        m = re.match(r'\s*([0-9a-f]+):\t(.*)', line)
        if m:
            t = re.sub(r'<[^>]*>', '', m.group(2)).strip()
            t = re.sub(r'^(j\w+|call|loop\w*)\s+0x[0-9a-f]+$', r'\1 T', t)
            ad.append(int(m.group(1), 16))
            ins.append(_ADDR.sub('A', t))
    return ad, ins


def function(lst, addr, size, exe=None):
    """The instructions of [addr, addr + size). A jump table right before a function can make the listing of the whole
    .text start an instruction too early or late; with exe given, such a function is disassembled on its own."""
    ad, ins = lst
    i = bisect.bisect_left(ad, addr)
    if exe and (i == len(ad) or ad[i] != addr):
        return listing(exe, addr, addr + size)[1]
    return ins[i:bisect.bisect_left(ad, addr + size)]


def coff_functions(path):
    """{plain name: (code bytes, set of relocated offsets)} of the functions in a COFF object."""
    d = open(path, 'rb').read()
    ns = struct.unpack_from('<H', d, 2)[0]
    sp, n = struct.unpack_from('<II', d, 8)
    opt = struct.unpack_from('<H', d, 16)[0]
    secs = [struct.unpack_from('<8sIIIIIIHHI', d, 20 + opt + 40 * k) for k in range(ns)]
    st = sp + 18 * n

    def name(raw):
        if raw[:4] == b'\0\0\0\0':
            o = struct.unpack_from('<I', raw, 4)[0]
            return d[st + o:d.index(b'\0', st + o)].decode('latin-1')
        return raw.rstrip(b'\0').decode('latin-1')

    syms, i = [], 0
    while i < n:
        raw, v, sec, t, c, a = struct.unpack_from('<8sIhHBB', d, sp + 18 * i)
        i += 1 + a
        if sec > 0 and t == 0x20:
            syms.append((sec, v, name(raw)))
    out = {}
    for sec, v, nm in syms:
        size, ptr, rel, nrel = secs[sec - 1][3], secs[sec - 1][4], secs[sec - 1][5], secs[sec - 1][7]
        ends = sorted(x[1] for x in syms if x[0] == sec and x[1] > v)
        e = ends[0] if ends else size
        rels = set()
        for k in range(nrel):
            va = struct.unpack_from('<I', d, rel + 10 * k)[0]
            if v <= va < e:
                rels.add(va - v)
        out[plain(nm) or nm] = (d[ptr + v:ptr + e], rels)
    return out


def score_object_function(code_rels, pe, addr, size):
    """Differing bytes between a function of an object and the retail exe (relocations masked); 0 is a match."""
    code, rels = code_rels
    r = pe.get(addr, size)
    if len(code) > size and (r[-1] == 0xC3 or r[-3:-2] == b'\xc2' or r[-1] == 0xCC):
        # an object function runs on into its jump tables, a config entry may stop before them
        code = code[:size]
    if r[-1] == 0xCC and len(code) < size:
        r = r.rstrip(b'\xcc')
        size = len(r)
    bad = abs(len(code) - size) * 4
    i = 0
    while i < min(len(code), size):
        if i in rels or (addr + i) in pe.rel:
            i += 4
            continue
        if code[i] != r[i]:
            bad += 1
        i += 1
    return bad
