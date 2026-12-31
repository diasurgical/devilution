"""List a function's original local variables, from the PlayStation symbols.

    python3 tools/match/psxlocals.py SCALPEL_DIR FUNC...

SCALPEL_DIR is a checkout of https://github.com/diasurgical/scalpel. Prints each function's locals in their original
order with their block depth: 1 is the function's own block. Try that list before guessing at declarations. The
PlayStation port has its own changes, so a local can be new or gone there.
"""
import glob
import os
import re
import sys

if len(sys.argv) < 3:
    sys.exit(__doc__)
found = {}
for path in sorted(glob.glob(os.path.join(sys.argv[1], "psx", "_dump_", "_dump_merge_c_src_", "**", "*"), recursive=True)):
    if not path.lower().endswith((".cpp", ".c")):
        continue
    text = open(path, encoding="latin1").read().replace("\r", "")
    for m in re.finditer(r"^[\w \*]+?\b(\w+?)(?:__\w*)?\([^\n]*\) \{\n(.*?)^\}", text, re.M | re.S):
        names = [(len(t), v) for t, v in re.findall(r"^(\t+)(?:register|auto|static) (.*?);", m[2], re.M)]
        if len(names) > len(found.get(m[1], [])):
            found[m[1]] = names
for func in sys.argv[2:]:
    print("%s: %s" % (func, "; ".join("%d %s" % n for n in found[func]) if func in found else "not found, or no locals"))
