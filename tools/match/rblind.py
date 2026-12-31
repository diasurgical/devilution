"""How far is a function from retail when registers don't count?

    python3 tools/match/rblind.py ORIG.asm OURS.asm [FUNC...]
    python3 tools/match/rblind.py -d ORIG.asm OURS.asm FUNC...      the diff itself

Reads two devilution-comparer listings (generate-full) and prints "FUNC lines blind size" for every function that
differs: the differing lines, and those left when registers, stack slots, frame set-up, the operand order of
compares and the direction of conditional jumps are ignored. 0 is a pure tie: the right code in another state. Start
with the functions where blind is not 0.
"""
import difflib
import re
import sys

ADDR = re.compile(r"\b0x[4-7][0-9A-F]{5}\b")
REL = re.compile(r"\$[+-]0x[0-9A-F]+")
REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[bs]p)\b')
JCC = {j: 'jS' for j in 'jl jg jle jge jnl jng jnle jnge'.split()}
JCC.update({j: 'jU' for j in 'jb ja jbe jae jnb jna jnbe jnae jc jnc'.split()})
JCC.update({j: 'setS' for j in 'setl setg setle setge setnl setng setnle setnge'.split()})


def blocks(path):
    lines = open(path, errors="replace").read().split("\n")
    res, func, cur = {}, None, []
    for i, l in enumerate(lines):
        if l == ";" and i + 2 < len(lines) and lines[i+1].startswith("; ") and lines[i+2].startswith("; size: "):
            if func is not None: res[func] = cur
            func, cur = lines[i+1][2:], []
        elif func is not None and l and not l.startswith(";"):
            cur.append(REL.sub("<rel>", ADDR.sub("<addr>", l)))
    if func is not None: res[func] = cur
    return res


def norm(lines):
    out = []
    frame = any(l == 'mov ebp, esp' for l in lines[:4])
    while lines and (lines[-1] in ('ret', 'int3', 'nop') or lines[-1].startswith('ret ')):
        lines = lines[:-1]
    for l in lines:
        if re.match(r'(push|pop) (ebp|ebx|esi|edi)$', l) or re.match(r'mov (ebp, esp|esp, ebp)$', l) or re.match(r'(sub|add) esp, ', l):
            continue
        l = re.sub(r'\[(esp|ebp)[^\]]*\]' if frame else r'\[esp[^\]]*\]', '[S]', l)
        l = re.sub(r'^lea (\w+), \[\1\+\1\*1\]$', r'add \1, \1', l)
        l = REG.sub('R', l)
        m = re.match(r'(\w+) (.*)$', l)
        if m:
            op, args = m.groups()
            op = JCC.get(op, op)
            if op in ('cmp', 'test', 'xchg'):
                args = ', '.join(sorted(a.strip() for a in args.split(',')))
            l = op + ' ' + args
        out.append(l)
    return out


def d(a, b):
    if a == b:
        return 0
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    return sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')


args = sys.argv[1:]
if len(args) < 2: sys.exit(__doc__)
diff = args[:1] == ['-d']
if diff:
    args = args[1:]
o = blocks(args[0])
a = blocks(args[1])
for f in (args[2:] or o):
    if f not in o: continue
    if diff:
        print('==', f)
        for l in list(difflib.unified_diff(norm(o[f]), norm(a.get(f, [])), 'orig', 'ours', lineterm='', n=1))[2:]:
            print('  ' + l)
        continue
    raw = d(o[f], a.get(f, []))
    if raw: print(f, raw, d(norm(o[f]), norm(a.get(f, []))), len(o[f]))
