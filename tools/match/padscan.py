"""Is a function that differs only in registers written wrong, or is only the compiler's state off?

    python3 tools/match/padscan.py [-n FROM:TO] FILE[:FUNC] RETAIL.exe comparer-config/VERSION.toml MAKEVARS...
    python3 tools/match/padscan.py player:StartStand diablo102.exe comparer-config/diablo-1.02.toml VERSION=102 VC42_DIR=...

Compiles Source/FILE.cpp with 0 to 31 (or FROM to TO) more unused names before FUNC, or after the includes, and lists for
every function from there on in how many of those states it matches retail. See "Compiler entropy" in docs/MATCHING.md:
exact in some state means the source is most likely right, the same distance in every state that it is not.
A function whose size differs from retail's is hundreds of bytes off from the first longer instruction on, so check a large
distance with rblind.py. The last lines are the states in which the most functions match.

Works in a copy of the tree in a temporary directory, with the caller's WINEPREFIX. Don't run two at once in one prefix; give each its own.
The state is the whole build's only where MakefileVC compiles each file by itself (1.00 to 1.07 without SPAWN or
HELLFIRE). For the others it is a guide, and a full build decides.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

import objcmp

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def place(lines, func):
    """the line to put the names at"""
    if not func:
        return max(i for i, l in enumerate(lines) if l.startswith("#include")) + 1
    for i, l in enumerate(lines):
        if re.match(r"[A-Za-z_][\w\s*]*\b%s\(" % re.escape(func), l) and not l.rstrip().endswith(";"):
            while i and lines[i - 1].strip():
                i -= 1
            return i
    sys.exit("no definition of %s" % func)


def main():
    args = sys.argv[1:]
    lo, hi = 0, 31
    if args[:1] == ["-n"]:
        lo, hi = map(int, args[1].split(":"))
        args = args[2:]
    if len(args) < 4:
        sys.exit(__doc__)
    name, _, func = args[0].partition(":")
    retail = objcmp.Retail(args[1], args[2])
    makevars = [v if "=" not in v or not os.path.exists(v.split("=", 1)[1]) else
                "%s=%s" % (v.split("=", 1)[0], os.path.abspath(v.split("=", 1)[1])) for v in args[3:]]
    src = "Source/%s.cpp" % name
    lines = open(os.path.join(REPO, src), newline="", encoding="latin1").read().splitlines(True)
    at = place(lines, func)
    seen = {}
    with tempfile.TemporaryDirectory() as tmp:
        tree = os.path.join(tmp, "devilution")
        shutil.copytree(REPO, tree, ignore=lambda d, names: [n for n in names if d == REPO and n in (".git", "private")
                        or n.lower().endswith((".obj", ".pch", ".pdb", ".idb", ".exe", ".asm"))])
        for n in range(lo, hi + 1):
            pad = "PAD_NAMES(scan, %x, %x, %x, %x)\r\n" % (n >> 12, n >> 8 & 15, n >> 4 & 15, n & 15)
            with open(os.path.join(tree, src), "w", newline="", encoding="latin1") as f:
                f.write("".join(lines[:at] + [pad] + lines[at:]))
            for f in os.listdir(tree):
                if f.lower().endswith((".pch", ".pdb", ".idb")):
                    os.unlink(os.path.join(tree, f))
            obj = os.path.join(tree, src[:-4] + ".obj")
            if os.path.exists(obj):
                os.unlink(obj)
            log = os.path.join(tmp, "log")
            with open(log, "w") as f:
                r = subprocess.run(["make", "-f", "MakefileVC", "main_files", "CC_SRC=" + src] + makevars, cwd=tree,
                                   stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT)
            if r.returncode or not os.path.exists(obj):
                sys.exit("%d names: the build failed\n%s" % (n, open(log, errors="replace").read()[-1500:]))
            for symbol, (code, refs) in objcmp.load(obj).items():
                d = retail.distance(objcmp.plain(symbol), code, refs)
                if d is not None:
                    seen.setdefault(objcmp.plain(symbol), []).append((n, d))
    total = hi - lo + 1
    for f, states in sorted(seen.items(), key=lambda x: sum(not d for _, d in x[1])):
        exact = [n for n, d in states if not d]
        if len(exact) == total:
            continue
        if exact:
            print("%-32s exact in %d/%d: %s" % (f, len(exact), total, " ".join(map(str, exact))))
        else:
            dist = sorted({d for _, d in states})
            print("%-32s never exact, %s bytes off" % (f, dist[0] if len(dist) == 1 else "%d to %d" % (dist[0], dist[-1])))
    score = {}
    for states in seen.values():
        for n, d in states:
            score[n] = score.get(n, 0) + (not d)
    print("most functions exact: %s; 0 names: %s" % (", ".join("%d at %d" % (c, n) for n, c in sorted(
        score.items(), key=lambda x: (-x[1], x[0]))[:5]), score.get(0, "not scanned")))
    print("%d of %d functions are exact in every state" % (
        sum(all(not d for _, d in s) for s in seen.values()), len(seen)))


if __name__ == "__main__":
    main()
