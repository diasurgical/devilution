#!/usr/bin/env python3
# status.py ORIG.asm COMPARE.asm NAME OUT.json: compare the original's listing with ours function by
# function and write the result for the Discord message (and a line for the job summary to stdout).
#
# Absolute addresses and jump/call targets are masked: our PDB build lays out code and data
# differently from the original link, so they would differ even where the instructions match.
import difflib
import json
import re
import sys

orig, comp, name, out = sys.argv[1:5]
ADDR = re.compile(r"\b0x[4-7][0-9A-F]{5}\b")
REL = re.compile(r"\$[+-]0x[0-9A-F]+")


def blocks(path):
    lines = open(path, errors="replace").read().split("\n")
    res, func, cur = {}, None, []
    for i, l in enumerate(lines):
        if l == ";" and i + 2 < len(lines) and lines[i + 1].startswith("; ") and lines[i + 2].startswith("; size: "):
            if func is not None:
                res[func] = cur
            func, cur = lines[i + 1][2:], []
        elif func is not None and l and not l.startswith(";"):
            cur.append(REL.sub("<rel>", ADDR.sub("<addr>", l)))
    if func is not None:
        res[func] = cur
    return res


o, c = blocks(orig), blocks(comp)
match = differing = 0
for func, ob in o.items():
    cb = c.get(func, [])
    if ob == cb:
        match += 1
        continue
    sm = difflib.SequenceMatcher(None, ob, cb, autojunk=False)
    differing += sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag != "equal")

res = {"name": name, "functions": match, "total": len(o), "lines": differing}
json.dump(res, open(out, "w"))
print(f"{match}/{len(o)} functions match ({100 * match / len(o):.1f}%), {differing} differing lines")
