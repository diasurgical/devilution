"""Compare compiled functions, addresses masked.

    python3 tools/match/objcmp.py Source/x.obj RETAIL.exe comparer-config/VERSION.toml [FUNC...]
        the functions of one object against a retail exe
    python3 tools/match/objcmp.py TREE_A TREE_B
        the functions that differ between the objects of two builds (TREE/Source/*.obj): what a change did

Stack and struct offsets count here, unlike in the CI score. What an address refers to (the right global, string or
callee) is not checked.
"""
import glob
import os
import re
import struct
import sys


def load(path):
    """{symbol: (code, [(offset, name it refers to, type)])} for every function of a COFF object"""
    b = open(path, "rb").read()
    nsec, _, symptr, nsym, opt = struct.unpack_from("<HIIIH", b, 2)
    strtab = symptr + nsym * 18

    def name(i):
        raw = b[symptr + i * 18:symptr + i * 18 + 8]
        if raw[:4] == b"\0\0\0\0":
            o = strtab + struct.unpack_from("<I", raw, 4)[0]
            return b[o:b.index(b"\0", o)].decode("latin1")
        return raw.rstrip(b"\0").decode("latin1")

    sections = []
    for i in range(nsec):
        s = 20 + opt + i * 40
        size, ptr, rel, _, nrel = struct.unpack_from("<IIIIH", b, s + 16)
        flags = struct.unpack_from("<I", b, s + 36)[0]
        relocs = [struct.unpack_from("<IIH", b, rel + k * 10) for k in range(nrel)]
        sections.append((b"" if flags & 0x80 else b[ptr:ptr + size], relocs, flags))
    funcs = {}
    i = 0
    while i < nsym:
        val, sec, typ, _, aux = struct.unpack_from("<IhHBB", b, symptr + i * 18 + 8)
        if sec > 0 and typ == 0x20 and sections[sec - 1][2] & 0x20:
            funcs.setdefault(sec - 1, []).append((val, name(i)))
        i += 1 + aux
    res = {}
    for sec, starts in funcs.items():
        code, relocs, _ = sections[sec]
        starts.sort()
        for k, (val, nm) in enumerate(starts):
            end = starts[k + 1][0] if k + 1 < len(starts) else len(code)
            refs = [(o - val, "$" if name(s).startswith("$") else name(s), t) for o, s, t in relocs if val <= o < end]
            res[nm] = (code[val:end].rstrip(b"\x90\xcc"), refs)
    return res


def plain(symbol):
    """the name without its decoration"""
    m = re.match(r"^[@_](\w+?)(@\d+)?$", symbol) or re.match(r"^\?(\w+)@@", symbol)
    return m.group(1) if m else symbol


class Retail:
    def __init__(self, exe, config):
        text = open(config).read()
        self.base = int(re.search(r"address_offset = (0x[0-9A-Fa-f]+)", text).group(1), 16)
        self.funcs = {n: (int(a, 16), int(s, 16)) for n, a, s in re.findall(
            r'name = "(.*?)"\s+addr = (0x[0-9A-Fa-f]+)\s+size = (0x[0-9A-Fa-f]+)', text)}
        self.exe = open(exe, "rb").read()

    def distance(self, name, code, refs):
        """differing bytes (0 is a match), or None for a function the config does not have"""
        if name not in self.funcs:
            return None
        addr, size = self.funcs[name]
        orig = bytearray(self.exe[addr - self.base:addr - self.base + size].rstrip(b"\x90\xcc"))
        ours = bytearray(code[:size].rstrip(b"\x90\xcc"))
        for off, _, _ in refs:
            for x in (orig, ours):
                if off + 4 <= len(x):
                    x[off:off + 4] = b"\0\0\0\0"
        return sum(p != q for p, q in zip(orig, ours)) + abs(len(orig) - len(ours))


def main():
    args = sys.argv[1:]
    if len(args) < 2 or len(args) == 2 and not os.path.isdir(args[0]):
        sys.exit(__doc__)
    if len(args) == 2:
        for b in sorted(glob.glob(os.path.join(args[1], "Source", "*.obj"))):
            a = os.path.join(args[0], "Source", os.path.basename(b))
            if not os.path.exists(a):
                print(os.path.basename(b), "only in", args[1])
                continue
            x, y = load(a), load(b)
            diff = [plain(n) for n in sorted(set(x) | set(y)) if x.get(n) != y.get(n)]
            if diff:
                print("%s: %s" % (os.path.basename(b), " ".join(diff)))
        return
    retail = Retail(args[1], args[2])
    total = match = 0
    for symbol, (code, refs) in sorted(load(args[0]).items()):
        n = plain(symbol)
        d = retail.distance(n, code, refs)
        if d is None or args[3:] and n not in args[3:]:
            continue
        total += 1
        match += not d
        if d:
            print("%s: %d bytes differ" % (n, d))
    print("%d/%d functions match" % (match, total))


if __name__ == "__main__":
    main()
