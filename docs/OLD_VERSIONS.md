# Diablo 1.00-1.04: working notes and handoff

How far the Visual C++ 4.2 builds (1.00, 1.02, 1.03, 1.04, Spawn 1.00) are, what has been established about them, the
tools in `tools/match/`, and what to do next. Read [MATCHING.md](MATCHING.md) first (the bar, the toolchains, compiler
entropy) and [VERSIONS.md](VERSIONS.md) for the facts about each version.

The five builds share almost all their code: treat them as one project. A fix to a function usually fixes it in several
versions at once, and a change for one version can break another, so every change is checked against all of them.

## Status

Functions that match, scored like the CI's accuracy job (instructions with addresses and jump/call targets masked;
`tools/match/compare.py`). The CI's own numbers (PDB build) can differ by a few.

| Version | Functions | Same-size differences | Size differences | Globals in place (initialised / .bss) |
|---|---|---|---|---|
| 1.00 | 1767 / 1773 | 4 | 2 | 1362 / 1362, 1541 / 1543 |
| Spawn 1.00 | 1207 / 1637 | 287 | 143 | |
| 1.02 | 1241 / 1778 | 334 | 203 | |
| 1.03 | 1349 / 1854 | 322 | 183 | |
| 1.04 | 1703 / 1852 | 81 | 68 | 1128 / 1181, 1111 / 1126 |

(branch `build_104` with master `7461575a` merged, 2026-12-21; rerun the tools for current numbers. Up to this date
`compare.py` counted some matching functions as different: objdump lost the instruction boundaries after a jump table)

1.00's last six: `DRLG_L4`, `LoadGame`, `SaveGame` (registers swapped in one loop), `MAI_Rhino` (retail tests
`snd_special` with `cmp 0 / je`; master's `(DWORD)... >= 1` gives `cmp 1 / jb`), `ParseCmd` (registers swapped in the
`MIS_TOWN` and `MIS_MANASHIELD` loops; its size only differs by the jump table), `OperateShrine` (being worked on).
`CheckCursMove` was a source difference: retail reuses `sx`/`sy` and a second `char` (master `7461575a`).

1.00's release build against retail (2026-12-21): every global in place (1395/1395, 1588/1588); the section layout,
`.rdata`, `.data` and `.rsrc` identical. What differs: the six functions; the order of the imports within each DLL
(and with it the call operands of every function that calls Windows, and the thunks at the end of `.text`: fixed with
`MSVCRT40.DLL`, below); `.reloc`'s
virtual size (0xec84, retail 0xee46; the relocations are the same 26247) and the header fields that follow from it.
LINK 4.20 sizes `.reloc` from the absolute (DIR32) relocations of every function it reads, including the ones it then
discards as unreferenced (tested: an unused function with 10 absolute addresses adds 20 bytes; calls and `/Zi` debug
relocations add nothing). So retail 1.00's objects held unused functions with about 225 absolute addresses (globals,
`switch` tables; no strings of their own: every string in retail's data is referenced) that ours lack. Ours discard
about 54 (`ErrOkDlg`, `DirErrorDlg`, `M_Face`, `IsTransLoaded`, `RoomLocOk`, ...). The same count, retail minus ours:
1.02 +200, 1.03 +119, 1.04 +125, Spawn 1.00 -257. Measured more exactly (2026-12-22): every DIR32 relocation LINK reads
counts 2 bytes, live or discarded, data or code; objects without them add nothing. A dummy unused function with 225
absolute addresses (to an existing global, so the data does not move) makes the header, the file size and every
section but `.text` identical to retail: then only the six functions differ (and 7 `.reloc` bytes around
`OperateShrine`'s relocations). The missing code had no strings (retail has none unreferenced) and no `app_fatal`
checks (those keep their messages in release: 68 "illegal player" strings). Candidates from the debug build
(`DIABDAT.MPQ` > `D1221A.MPQ` > `diablo.exe`, strip 0x24 bytes): the cheats in debug.cpp (32) and `ToggleLighting`/
`ToggleLighting_2` (14) if 1.00 compiled them outside `_DEBUG`; the rest is not identified. Until it is,
`unused_reloc_pad` at the end of debug.cpp (1.00 only, labelled as a placeholder, not original code) carries the 225:
with it 1.00's exe differs from retail by 198 bytes, all in the six functions and `.reloc`'s 7. Replace it with the
real functions when they are found (each DIR32 they bring takes one off its count). The import order needs
the original `MSVCRT40.DLL` (VC4.2 `REDIST/ANSI`, MakefileVC `MSVCRT40_DIR`): LINK sorts with its `qsort`, which is
not stable, and Wine's built-in one orders equal keys differently. The riivaaja toolchain does not have it.

Before that merge 1.02 was at 1332, 1.03 at 1432 and Spawn 1.00 at 1209: their `PAD_NAMES` counts are from then and
have not been retuned for the merged source. 1.04's were (1362 -> 1447).

None of them is byte-identical yet. 1.00 and 1.04 have their link order, import tables, resources and timestamps
(`PE_TIMESTAMP=1`) right, so once every function and global matches, the release build should be the retail exe.

## Padding is automatic: `filepads.py`

    tools/match/filepads.py 104 --apply          # every file, about 8 minutes; or name files: filepads.py 104 engine inv

Compiles every file with 0..31 extra names, which shows the counts each function matches retail with, then places the
fewest `PAD_NAMES` that satisfy the most functions. Run it after source changes. It took 1.04 from 1471 to 1662, and back from 1657 to 1689 after the next merge.

**The precompiled header changes the code.** VC4.2 generates other code when it reuses the `Diablo.pch` of the file
before (`/YX`) than when it parses the headers itself. 1.04 is therefore built without it (MakefileVC): a file compiles
the same alone and in the build, and a change in one file no longer moves others. 1.00, 1.02, 1.03 and Spawn 1.00
still share the header. `filepads.py` replays every file with the `Diablo.pch` and `vc40.pdb` the build left before
it, in a tree where it recorded the build: VC4.2 accepts a header only at the path it was made at and otherwise makes a
new one without a word (`monster.cpp` in 1.00: 144 functions in place, 113 in a copy). So it is exact for these
versions too, as long as the change is a file's own pads; anything that changes the header a file leaves (below) can
still move the files after it.

## Don't tune by hand: start with `classify.py`

Most functions that don't match are right already. VC4.2 picks registers and operand order by how many names were
declared before, so a function can differ from retail although its source is the original's, and the padding
(`PAD_NAMES`, `PAD_PRE`) only stands in for names the original headers had. Time spent on those by hand is wasted.

    tools/match/build.sh 104 /tmp/m/b104
    tools/match/classify.py 104 /tmp/m/b104 --json /tmp/m/c104.json     # about 5 minutes
    tools/match/showdiff.py 104 /tmp/m/c104.json FUNC...                # the difference without the noise

    tools/match/shuffle.py 104 /tmp/m/c104.json --tries 100 --json /tmp/m/s104.json   # about 8 minutes

`classify.py` sorts the failing functions into **state** (some padding gives retail's code: the source is right, leave it),
**order** (the right instructions, another order) and **code** (other instructions). `shuffle.py` then takes
the last two and puts random numbers of names before every global and function at once; whatever comes out as retail's
code that way has the right source too, even if it looked like a real difference. Work on what is left.

Test an idea for a function with `shuffle.py VER,VER --variants V.py FUNC` (not with `variant.py`, where the noise
hides a correct idea): 0 proves it for that version. Then build 1.09b and Hellfire 1.01 and compare byte for byte.
When several functions in "order" or "code" show the same swap (`a + b` for `b + a`, the operands of a `cmp`), look for
one shared cause in the headers before touching their source, as with `plr`:

- **`plr`'s place among the header names** (1.04). In 1.02-1.04 `plr` is a pointer, and retail computes `plr + offset`
  where we had `offset + plr`. The files disagree on where `plr` was declared: the ones in `PLR_LATE_104` (MakefileVC)
  need it later than the rest, probably because every original file included its headers in an order of its own.
  Setting that per file matched about 35 functions without a source change. 1.02 and 1.03 have the same pointer and
  have not been tried. The same may hold for other header globals (`myplr`, `monster`, `missile`, `object`).
- A padding line before a file's first `#include` changes 1.09b's and Hellfire 1.01's code. Put per-file settings in
  MakefileVC.

## What is established

For the VC4.2 versions, beyond MATCHING.md:

- **Link order.** Retail links the objects in its own order, not by name. `MakefileVC` has `OBJS_100` and `OBJS_104`;
  `tools/match/linkorder.py VER BUILD` reads the order from retail's code and data addresses, including the objects
  without code (`itemdat`, `misdat`, `monstdat`, `objdat`, `spelldat`, `textdat`, placed by their tables). 1.02 and
  1.03 still link by name; 1.03's order is 1.00's with `fault` after `monstdat` (from `linkorder.py`).
- **Imports.** The system libraries come before `storm.dll` (lower case: 1.00 by name, 1.04 by ordinal) and
  `diabloui.dll`. The DiabloUI import hints count every export of the real DLL: `DiabloUI/diabloui_old.def` lists them
  (five that no version imports; 1.00 and 1.02 lack `UiCategoryCallback`).
- **Globals.** VC4.2's `.bss` follows a hash of the names, so names decide the layout. Anders' 1.00 names
  (`#define x 1.00name` blocks in `automap.h`, `cursor.h`, `doom.h`, `diablo.h`, `msg.h`, `nthread.h`, `help.cpp`,
  `inv.cpp`, `player.cpp`, `stores.cpp`) also fit 1.04, as do 1.00's `player_state` in `nthread.cpp`, `help_unused`,
  `level_seeds` and unused variables. 1.00-1.04 have no `sginfinity` (`storm.h`): no `0x7F800000` constants and no
  4 bytes per file. `tools/match/globals.py VER BUILD --wrong` lists what is still misplaced (1.04: `msg.cpp`'s
  `sgLocals` spacing, `player.cpp` around `myplr`).
- **1.02 and 1.03 look like 1.04** in all of the above, so the guards are `VERSION < 105`.
- **1.00 and 1.04 share code, not counts.** 1054 of their 1762 common functions are identical in the retail exes, so
  1.00's source fixes carry over, but 1.00's `PAD_NAMES` and `PAD_PRE` make 1.04 worse (1190-1207 functions).
- **Text alone matters to VC5.** Lines that Hellfire 1.01 skips still changed its `SHA1ProcessMessageBlock` when they
  stood after the `#include` of `setmaps.cpp`, which is compiled just before `sha.cpp`. Check Hellfire 1.01 byte for
  byte after any edit, padding included.
- **`PAD_NAMES`** (`defs.h`): per file, a count of unused prototypes that stands in for declarations the original
  headers had. VC4.2 numbers symbols in declaration order and breaks ties with those numbers, so the count changes
  register allocation across the whole file. `tools/match/padsweep.py VER -16 16` finds the best count per object
  with full builds. The effect repeats every 32 names, so `-16 16` covers everything.
- **How the loop ties work** (2026-12-22, measured on a small file with VC4.2 alone, `/O1 /Gr /G5`): a loop that
  walks an array with a counter (`for (i = 0; i < n; i++) f(a[i])`) gets its two registers from comparing two symbol
  numbers mod 32: the counter variable's and a temporary made for that loop. Every strength-reduced loop before it
  moves the temporary 4 names on, and so does every local declared in the function; calls, dead statements and
  block-scope prototypes move nothing. So one pad slides every loop of a function at once, and loops with the same
  counter keep fixed distances. That is why `SaveGame` (only the `SaveMissile` loop swapped: at pad 0x23 that loop is
  right and the 112x112 loops go wrong) and `ParseCmd` (its two `missileactive` loops) stay at 7 and 13 under every pad,
  local order, unused-local count (0-7), `i`/`j` choice per loop, loop form and header position tried.
- **Local declaration order** decides register and operand ties within a function. `tools/match/declsearch.py` searches
  it for all four versions at once. It found 6 matches for 1.04 (plus 4 for 1.02 and 5 for 1.03), and `PlaceGroup` for 1.03.

## Tools (`tools/match/`)

All take a version as `MakefileVC` does (`100`, `100s` for Spawn 1.00, `102`, `103`, `104`, ...) and find the toolchain
through `TOOLCHAIN` (the riivaaja bundle, default `~/Downloads/toolchain`). Scratch builds go to `MATCH_WORK`
(default `/tmp/devilution-match`). They need wine, make, python3 and objdump (binutils).

| Tool | What it does |
|---|---|
| `build.sh VER OUT [SRC]` | Copies the tracked files of the repo (with uncommitted changes) to OUT and builds VER there with the retail libraries, `MAP=1` and `PE_TIMESTAMP=1`. About 30 s. |
| `compare.py VER BUILD [--list] [--base OTHER]` | Functions that match retail; `--list` the ones that don't (object, differing instructions, same size or not); `--base` what a change fixed and broke. |
| `globals.py VER BUILD [--wrong] [--base OTHER]` | How many neighbouring globals keep retail's spacing; `--wrong` lists the gaps (at an object boundary: link order; inside an object: a missing or extra variable, a name, an initialiser). |
| `linkorder.py VER BUILD` | Retail's object order from code and data. |
| `pads.py get/set/shift VER` | Read or change the `PAD_NAMES` counts of one version (CRLF-safe; touches only that version's branch). |
| `filepads.py VER [FILE...] [--apply]` | Places the `PAD_NAMES` of a version function by function (above). |
| `headerpads.py VER FUNC --names A,B [--shifts K,...]` | Moves one header declaration among the names, under the file's `PAD_` flag, and rebuilds up to the file for each try (exact, about 3 min of one core a try). |
| `padsweep.py VER FROM TO [--apply]` | Full builds with every count shifted by each d, best d per object. |
| `declsearch.py FUNC... [--vers ...] [--apply]` | Pairwise-swap search of a function's leading local declarations, single-file compiles scored against every version's retail. |
| `classify.py VER BUILD [--json FILE]` | Sorts the failing functions into right source (state), order and real code differences. |
| `shuffle.py VER JSON [--tries N]` | Proves more sources right with random padding everywhere; `--variants V.py FUNC` tests source ideas the same way; `--guards FUNC` flips each version condition of the function, which finds branches given to the wrong version. |
| `showdiff.py VER JSON FUNC...` | A function's difference from retail at the padding that comes closest. |
| `variant.py FUNC VARIANTS.py [--apply NAME]` | Hand-written source variants of one function (text replacements), each compiled for all versions and scored against retail. |

A typical loop:

```
tools/match/build.sh 104 /tmp/m/b104
tools/match/compare.py 104 /tmp/m/b104 --list > before.txt
# change something
tools/match/build.sh 104 /tmp/m/b104new
tools/match/compare.py 104 /tmp/m/b104new --base /tmp/m/b104
```

and before committing, the same for 100, 100s, 102 and 103, plus a byte comparison of the 1.09b and Hellfire 1.01
release builds with retail (`build.sh 109b`, `build.sh hf101`, `cmp`).

## Rules that bit before

- **Evidence**: the binaries, the PlayStation symbols, the 1996-12-21 debug build and the Mac builds (MATCHING.md). Do
  **not** use the leaked original Hellfire source (a `diablo-hellfire` repository with Condor copyright headers), not
  even as a hint: code modelled on it cannot go into the project.
- **Line endings**: `Source/` and most files are CRLF. Edit them in binary mode or with tools that keep CRLF; a Python
  text-mode rewrite turns a whole file into a diff. `Source/sound.cpp`, `_asm.cpp` and `_render.cpp` are mixed.
- **Single-file compiles** agree with the full build for about 90% of the functions; judge every change with full
  builds of all versions.
- **One change, all versions**: a local reorder, a header declaration or a `PAD_NAMES` count changes codegen in other
  versions (VC4.2 for 1.00-1.03, VC5 for 1.05-1.08 and Hellfire). Keep 1.09b and Hellfire 1.01 byte-exact.
- **Parallel builds**: VC5's linker under one Wine prefix can collide on its temp files (`LNK1104 ... lnk3`); rerun
  such a build alone. Every compile in parallel needs its own `/Fd` (`vc40.pdb` collisions).
- **Nothing right after the `#include`s** in versions with a shared header: an `#if` block there, even one 1.00 does
  not compile, is part of what `/YX` precompiles, and changes the code of the next file that reuses it (a 1.04 pad at
  the top of `dthread.cpp` cost 1.00 three functions in `effects.cpp`). Put pads before the first function instead.
  1.00 runs out of names the same way: a new local name in a function (`gold` in `GoldAutoPlace`) shifts the
  functions after it, and the next 1.00 pad takes one name less.
- `DiabloUI/diabloui.res` is not tracked; `build.sh` copies it from the repo when present.
- `make clean` deletes `vc42lib/` and `vc5lib/`, which hold two tracked `.def` files: restore them with git.

## Search log

- 1.00, 2026-12-21: `DRLG_L4`, `LoadGame`, `SaveGame` swap the pointer and the down-counter of one inner loop
  (`pdungeon = dungeon` for level 16; the `dDead` and `automapview` loads; `SaveMonster(monstactive[i])`). Not found
  with: 32 shifts of the whole file, 200 random pads in the .cpp (exact replay), every order of the leading locals
  (`DRLG_L4`, `SaveGame`), every `i`/`j`/`k` for those loops, moving `nummonsters` or `monstactive` in monster.h
  (`headerpads.py`: no effect at all). The first `pdungeon` copy of `DRLG_L4` matches; the second, same code, does not.
  `ParseCmd` (1.00): not with the function's own `mi`/`addGolem` in those loops, nor 200 random pads in msg.cpp.
  `CheckCursMove`: pads and local orders got from 20 differing instructions to 12, never 0; the answer was reused
  variables (above). When a function resists every pad, look for variables the original shares.
- Found this way on 2026-12-19, all holding for 1.00-1.04: `S_SSellEnter`/`S_WSellEnter` compute `idx` last; `CowSFX`
  has an `if`/`else`; `SetPlrAnims` sets `_pSFNum` in both branches; the Draw functions of scrollrt.cpp read the frame
  count once as `DWORD` and once as `int`; `scrollrt_draw_cursor_item` computes width and height in one expression;
  `recv_plrinfo` has a `?:` in the call. Not for the three `scrollrt_draw_*dungeon*` functions: the `int` read breaks
  1.09b and Hellfire 1.01 there (1.04's `scrollrt_draw_dungeon` gets closer with it).
- 2026-12-20: `CelDraw`, `CelBlitFrame` and `CelDrawLight` have no `nCellStart` local; `DrawPlayer`/`DrawClippedPlayer`
  test `nLVal >= 5` and `DrawDeadPlayer` uses `?:` in 1.04 as in 1.00; `NetSendCmdGItem` sets `dwTime` first;
  `fault_unknown_module` subtracts `DWORD`s; `GoldAutoPlace`'s second loop is written like its first (0 in 1.00 and
  1.04, not in 1.02 and 1.03).
- `MAI_Snake`, `M_Enemy` and `On_REQUESTGITEM` are compiler state, not source: retail 1.00 has the same code there
  apart from register and operand choices, and our source gives it.
- Still open after `shuffle.py`: in 1.00 `CheckCursMove`, `OperateShrine`, `MAI_Rhino` (others of its 46 differ only in
  operand order, or share their code with a version where they match); in 1.04 about 70, among them
  `DrawAutomapPlr`, `GetMissileVel`, `DeltaLoadLevel`, `AutoGetItem`, `CheckInvPaste`.
- `classify.py` on 2026-12-19: 1.04 has 253 functions with the right source, 78 in another order and 57 real
  differences; 1.00 has 15, 21 and 10.

So nobody repeats work:

- `OperateShrine` in 1.00 (2026-12-23, exact single-file compiles in recorded trees, 107 bytes / 6 regions off): all
  six differences are register or address choices between equally used values (e.g. Sacred: which two of `_pMana`,
  `_pMaxMana`, `_pMaxManaBase` stay in registers; retail, the 1996-12-21 debug build and ours each pick another pair).
  The debug build has retail's structure case for case (only its asserts differ), so no statement is missing. Tried,
  none below 107: the pad's count 0-2047 (only the count matters, mod 32 is not enough but 27 + 32k is best; the pad's
  id and splitting it change nothing; extern variables, enum constants, struct tags and typedefs count like
  prototypes), counts 0-255 x 1-7 extra locals, a full move/insert climb of the 13 locals and 2432 random orders,
  block-scope unused locals (only their number matters), 157 single comparison/`++` rewrites and six forms of
  Gloomy's damage clamp (all compile identically). Gloomy's tie is never right in any count x locals combination.
- `declsearch.py` over all 436 functions that are the same size as retail in at least one of 1.00-1.04 was started on
  2026-12-13, ordered by the number of versions they fail in; the first 19 gave `PlaceGroup` (1.03). Close but not
  exact (single-file scores per version 1.00/1.02/1.03/1.04 after the search): `PlaceUniqueMonst` 12/2/1/1,
  `M_ClearSquares` 1/3/8/1, `Cl2DrawOutlineSafe` 64/124/63/95, `MAI_Lazhelp` 10/7/3/137. `LineClearF` reaches 0 in
  1.03 single-file but not in the full build. The rest of the list still has to be run.
- `PAD_NAMES` for 1.04: swept again (-16..16) after the 2026-12-19 merge with master; 23 files changed.
- `snd_get_volume` (all versions, 2 bytes longer than retail): retail compares a register copy of `v` after
  `*value = v`, ours re-reads `v` from the stack. Comparing `v` instead of `*value`, splitting the declaration and a
  cast all compile the same; not solved.

## Next steps

In order of payoff per hour:

1. **Run `declsearch.py` on more functions**, especially those failing in several versions (`compare.py --list` for
   each version, intersected). It needs two or more leading declarations; 54 of 1.04's same-size failures have none.
2. **Other mechanical levers** for same-size differences, not automated yet: statement order (`/O1` reorders
   independent stores, but ties follow the source), `extern` blocks for file-local globals right after the includes
   (MATCHING.md), the order of the `#include`s.
3. **Retune 1.02, 1.03 and Spawn 1.00** with `filepads.py` (see the precompiled header note above). Add the link
   orders of 1.02 and 1.03 (`linkorder.py`).
4. **Size differences** (about 200 per version): real source differences. Compare retail's code with ours
   (`objdump -d` at the config address), check the neighbouring versions, the Mac 1.04 build and the PlayStation
   symbols, and add version branches where the binaries differ. Start with the smallest.
5. The remaining globals (`globals.py --wrong`), then a release build compared byte for byte.
