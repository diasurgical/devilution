# Matching the original builds

The source reproduces every known PC release of Diablo, Spawn and Hellfire, byte for byte from one tree, each with its
own compiler. This document explains how to build them, how to change the code without breaking them, and what we
learned about the compilers along the way, for anyone matching something built with Visual C++ 4.2 to 6.0.
Facts about the versions themselves (hashes, toolchains, what changed) are in [VERSIONS.md](VERSIONS.md).

- [Building the variants](#building-the-variants) and [byte-identical builds](#byte-identical-builds)
- [Changing the code](#changing-the-code): what is safe, what isn't, and how to repair a build
- [Compiler entropy](#compiler-entropy), [stack slots](#stack-slots) and [hidden structure](#hidden-structure): why code
  that looks right doesn't match
- [Matching another build](#matching-another-build): the order of work

## Building the variants

`MakefileVC` builds every version; the toolchain is picked from the variables:

| Variables | Builds | Compiler |
|---|---|---|
| (none) | Diablo 1.09b | VC5 SP3 front end + VC6 PP back end |
| `VERSION=109 SDK_INC_DIR=...` | Diablo 1.09 (needs [two DirectX headers](#byte-identical-builds)) | same |
| `VERSION=108` | Diablo 1.08 | VC5 SP3 front end + VC6 SP3 back end (`C2_DLL`, default `$(VS6_DIR)/VC98/Bin/C2_8447.DLL`) |
| `VERSION=107` | Diablo 1.07 | VC5 SP3, no precompiled header |
| `VERSION=105` | Diablo 1.05 | VC5 SP3, `/O2 /Ob2` |
| `VERSION=100`, `102`, `103`, `104` | Diablo 1.00-1.04 | VC4.2 (`VC42_DIR`) |
| `SPAWN=1` plus `VERSION=100`, `108`, `109` or none | Spawn | as retail |
| `HELLFIRE=101` (or `HELLFIRE=1`) | Hellfire 1.01 | VC5 SP3 |
| `HELLFIRE=100 VC50_DIR=...` | Hellfire 1.00 | VC5 RTM, LINK 5.00 |
| `MAKE_BUILD=pdb` | any of the above with a PDB, for the comparers | |

Toolchain locations: `VS6_DIR`, `VC5_DIR` (VC5 SP3's `VC`), `VC50_DIR` (VC5 RTM), `VC42_DIR`. The notes at
the top of `MakefileVC` list the DLLs a copied ("portable") installation needs. `MAP=1` also writes a link map.

In the source, `VERSION` is 100..109 (defs.h defaults to 109; 1.09 and 1.09b are the same code) and
`HELLFIRE` is undefined or the Hellfire release, 100 or 101; `GAME_VERSION` follows from them. Hellfire
forked from 1.04, so a Hellfire build has `VERSION` 104: it takes 1.04's side of every `VERSION` condition,
and `HELLFIRE` appears only where Hellfire differs from 1.04 (`#if !defined(HELLFIRE) && VERSION < 105`,
`#if HELLFIRE >= 101`; an undefined `HELLFIRE` is 0 there). The MinGW, `.dsp` and `.vcxproj` builds never set
`VERSION`, so they build 1.09b (`Hellfire.dsp` Hellfire 1.01).

LINK 4.20 and LINK 5.00 read neither VC6's import libraries nor its objects, so those builds make their own Storm stub
(and PKWARE library for VC4.2) in `vc42lib/` and `vc50lib/`. Hellfire links a `hellfrui.dll` stub
(`DiabloUI/hellfrui.cpp`/`.def`, the 22 exports Hellfire imports, with Hellfire's arguments).

## Byte-identical builds

A release build (no `MAKE_BUILD`) has retail's md5 ([VERSIONS.md](VERSIONS.md#executables)) when it gets the original
inputs:

```
make -f MakefileVC MSVCRT_DIR=... SDK_LIB_DIR=... PKWARE_LIB=.../IMPLODE.LIB PE_TIMESTAMP=1
```

| Option | Input | Without it |
|---|---|---|
| `MSVCRT_DIR` | directory with Visual C++ 5.0's `MSVCRT.DLL` (5.00.7022, `VC/REDIST` on its discs), for the linker to run against | under Wine, import tables and folded functions differ |
| `MSVCRT40_DIR` | 1.00-1.04 only: directory with Visual C++ 4.2's standalone `MSVCRT40.DLL` (default `$(VC42_DIR)/REDIST/ANSI`), for LINK 4.20 to run against | import tables differ |
| `SDK_LIB_DIR` | directory with the Win32 import libraries of the Platform SDK, November 2000 (1.00-1.08 and Hellfire use their compiler's own and ignore this) | import tables differ |
| `PKWARE_LIB` | PKWARE's Data Compression Library, `IMPLODE.LIB` | links the C version in `3rdParty/PKWare` |
| `PE_TIMESTAMP=1` | writes retail's link time into the header | the current time |
| `SDK_INC_DIR` | 1.09 and Spawn 1.09 only, required: directory with the DirectX 8.0 SDK's `dsound.h` and the DirectX 7 `ddraw.h` of the same Platform SDK | |
| `PYTHON` | python3 (the default), for `tools/render_asm.py`, which makes the renderer's assembler source | compiles `render.cpp`: runs the same, other bytes |

Start from a clean tree (no `*.obj`, `Diablo.pch`, `vc40.*`, `vc50.*` or `vc60.*` left over).

`tools/match/md5all.sh` builds all fifteen and checks their md5s.

### Riivaaja

[diasurgical/riivaaja](https://github.com/diasurgical/riivaaja) is the build environment; its README explains
how to build with it, with or without Docker, and how to make a new bundle.

- **The image** (`ghcr.io/diasurgical/riivaaja`): Wine 8.21, make and python3, nothing else. The Wine version is part of
  the toolchain, because the compilers and linkers call into Wine's own DLLs. Under Wine 4.0.3 VC5 rounds two `double`
  constants of Hellfire 1.01 (`0.8` and `0.95`) one unit in the last place off, and Alpine 3.22's Wine 10.7
  gives a release exe that differs all over; Wine 7.8 and 8.21 give the retail one. Before changing the
  image's Wine, check that every release build is still byte-identical.
- **The bundle**: the toolchains (VC4.2, VC5 RTM, VC5 SP3, the VC6 parts), cvdump, every retail exe as
  `golden/retail/{diablo,spawn,hellfire}-<version>.exe`, and the original libraries.

### CI

`.github/workflows/vc6.yml`:

- `build`: every version, artifacts uploaded.
- `accuracy`: the PDB build of each version against the retail exe, both disassembled by
  [devilution-comparer](https://github.com/diasurgical/devilution-comparer) with that version's
  `comparer-config/*.toml`. LINK 4.20/5.x put code at file offset 0x400, so the job pads our exe to look like a VC6 link.
  `.github/scripts/status.py` counts the functions that match with addresses and jump/call targets masked; the score is
  in the job's summary. The job then builds the release exe with the original libraries and fails if it isn't identical
  to retail; the score tells how far off the code is.
- `notify`: a Discord message per master push with every score and the milestones reached.

`.github/workflows/release.yml` runs the same jobs when a version tag (`1.2.3`) is pushed, stops if one of the versions in
its `EXACT` list isn't byte-identical, and attaches the executables to a draft release. Those are the `build` job's, made
without the original libraries and link time, so their md5s are not retail's.

## Changing the code

All fifteen builds must stay byte-identical. That leaves plenty of room for cleanups, but the compilers react to things
that don't change the meaning of the code.

| Change | Effect |
|---|---|
| Comments and blank lines below `#include "all.h"` | None known. Above the include, any text (even an empty `#if`) can change the precompiled header, and through it other files |
| Replacing a constant by a `#define` | None in VC5. Macro names count in VC4.2, at least in front of the headers, so check its builds |
| A new enumerator, prototype, `extern`, typedef or struct | Moves the count of every name after it, in every file that sees it. Breaks many functions; a macro is often the way out |
| Renaming a local or a parameter | No effect found in VC4.2 |
| Renaming a global variable | Can move it in `.bss`, which VC4.2 and VC5 order by the variable's name |
| Adding or removing `= 0` on a global | Moves it: VC4.2 keeps zero-initialised globals in `.data`, VC5 puts them after the uninitialised ones in `.bss` |
| Reordering locals, moving them into or out of a block | Can change the code, mostly in VC4.2 |
| Adding, removing or resizing a function, even an unused one | Can change which copy of [identical functions](#identical-functions) the linker keeps |
| Moving code between files, or changing which files include what | All of the above |

How to work:

1. Before starting, run `tools/match/md5all.sh BEFORE` to have a good build to compare with.
2. Make one kind of change at a time, and keep mechanical changes apart from ones that touch expressions or declarations.
3. Run `tools/match/md5all.sh AFTER`. Pass the version's ID (`1.04`, `hellfire-1.01`) to build only some. 1.00, 1.05,
   1.09b and Hellfire 1.01 cover most of the compilers and are a good first look.
4. If one differs, `tools/match/objcmp.py BEFORE/ID AFTER/ID` lists the functions that changed:
   - **The function you edited**: the new form isn't equivalent for that compiler. Use another form, or keep the old one.
   - **Other functions**: the change moved the compiler's state ([compiler entropy](#compiler-entropy)). Find a form that
     declares as many names as before, such as a macro instead of an enumerator, before thinking about re-fitting
     [pads](#pads).
   - **None**: the linker. Look at the order of globals, the imports and the [identical functions](#identical-functions).

Single-file compiles are a quick guide, but they don't reproduce everything the full build does: files affect each other
through the precompiled header and the PDB.

Rules for what goes in:

- A version condition needs evidence: that version's binary, the PlayStation symbols
  ([scalpel](https://github.com/diasurgical/scalpel)) or the 1996-12-21 debug build. Prefer a form that matches every
  version over a condition.
- A name chosen because it gives retail's `.bss` order counts as evidence unless something contradicts it (a PSX or
  Hellfire name for the same variable).
- A form that matches but reads worse is fine when it's the original's. Say why in the commit message, and in a
  comment when it only exists for the code generator, e.g. `s++` for a constant.

### Pads

Much of a function's register allocation depends on how many names were declared before it. Our headers don't declare
exactly what the original ones did, so unused declarations stand in for the difference. They add no code or data, and they
are filler, not evidence of what the original headers held:

- `PAD_NAMES` and its per-version forms (`PAD_100`, `PAD_102`, `PAD_HF`, ...; the list is in defs.h) declare names in
  the source files and headers.
- `PAD_HDR` (types.h) and `PAD_PRE` (padpre.h) declare names in front of the game's headers. `MakefileVC` sets the count
  for each file in the versions that compile each file on its own: 1.00 to 1.07 and Spawn 1.00.
- Switches such as `PAD_PLAYER_FIRST` or `PAD_MONSTER_LATE` (all.h) move a header for one file, and ones such as
  `PAD_PLR_GAP` (player.h) put names between the globals of a header.

A change to the declarations in front of a pad makes it stale. Adding or removing the same number of names in the nearest
pad often repairs that. Otherwise find a new count with `tools/match/padscan.py`.

### Identical functions

The linker folds identical functions into one copy, and which copy it keeps depends on every function it sees, including
unused ones it then drops. It sorts all candidates by size with the C runtime's `qsort`, which is not stable (hence
`MSVCRT_DIR`), and keeps the first of each identical set. The unused `zzdummy` functions at the end of `appfat.cpp` stand in
for unknown unused code of the original; their count and sizes, different per version, pick the copies retail kept. If the
md5 stops matching while every function is the same, suspect this first.

## Comparing

- **`tools/match/`** has small scripts that need Python 3 only; each file's header has the details:

  | Tool | Use |
  |---|---|
  | `md5all.sh` | builds every version in parallel and checks the md5s |
  | `objcmp.py` | the functions of one object against a retail exe, or the functions that differ between two builds |
  | `rblind.py` | per function, how much still differs when registers and stack slots don't count: 0 is a tie, anything else is worth reading |
  | `padscan.py` | compiles a function in many compiler states, tells a wrong spelling from entropy and lists the best states |
  | `psxlocals.py` | a function's original locals, from the PlayStation symbols |

- **devilution-comparer** shows one function side by side: `devilution-comparer RETAIL.exe Diablo.exe FUNC` (with the right
  config copied to `comparer-config.toml` next to it), or `generate-full` for all of them as CI does. Leave
  `--no-mem-disp` off when stack or struct offsets matter. Pad the header for non-VC6 links, as [CI](#ci) does.
- **[reccmp](https://github.com/isledecomp/reccmp)** is stricter: it names globals, strings, imports and call targets
  through our PDB and compares jump tables. It needs the functions as a CSV (name and address, from the toml) and a map
  of the retail data, which can be built by pairing the instructions of matched functions.

A 100% score is not a byte-identical exe. The listings mask addresses, so a function can count as a match and still use the
wrong global, string, struct field, stack slot or case order; 1.00's `S_StartConfirm` did. The PDB build also places data
differently and doesn't fold identical functions.

`comparer-config/*.toml` give each function's address and size in a retail exe. To make one for a new version, build
the nearest version with the right compiler, find our compiled functions in the exe by their bytes (relocations as
wildcards, unique hits only), then extend through the call graph: a mapped caller's n-th call goes to the callee's
counterpart. Check every entry for:

- **Look-alikes**: byte search can land on a sibling function. Strings, callees and neighbours decide.
- **Fused entries**: a size that runs to the next call target swallows a function only reached through a
  pointer or a tail jump (`WindowProc`, `dthread_handler`). Each entry must end in a `ret` or a tail `jmp`.
- **Jump tables**: a size that stops before one hides it from the listings.
- **Folded functions**: retail has one address for all identical copies; the toml names it once.
- **Dropped functions**: old versions have functions that later ones don't (`alloc_plr`, `TriggerBreak`).

## Compiler entropy

The biggest time sink in matching. These compilers change register allocation, operand order and frame layout in functions
you didn't touch:

- **VC5**, also as the front end of 1.08 to 1.09b, reacts to the number of names declared before the globals a function uses.
  Functions, parameters, variables, typedefs and enumerators each count one; macros don't. The effect repeats, every 64
  names in 1.09b and every 512 in Hellfire 1.01. Declarations after those globals change nothing. For example, `SpawnPremium`,
  `SpawnWitch` and `SpawnHealer` in `items.cpp` depend on how many names come before `premiumitem`, `witchitem` and `healitem`
  (`stores.h`).
- **VC4.2** is worse. It orders the operands of commutative operations and comparisons, and from that often the registers,
  by the number of names declared before each symbol, modulo 32: header globals, the file's own globals, parameters
  and locals all count. Swapping a comparison's operands in the source does nothing; reordering a function's leading
  declarations does. It also depends on running numbers the compiler does not reset, so a change to one function can move
  the ones after it, and on source position (pasting a header in instead of including it changes code).
- Files affect each other through the PCH and the PDB (`vc40.pdb`, `vc50.pdb`), so a partial rebuild can differ from a
  clean one. Compare clean builds.

So a function that differs only in registers may be right already. To tell entropy from a wrong spelling in VC4.2, compile
it in many states (different numbers of unused names before it, `padscan.py` does this) and look at the whole range, not
at one result:

- Exact in some state: the source is most likely right, and only the state is left.
- The same number of bytes off in every state: the spelling is wrong.
- Exact in very few states: probably entropy, but often a sign that the locals are in another order than the original.
  `MY_PlrStringXY` matched 1.04 in 1 of 32 states with the wrong order and in 14 with the right one. Functions that look
  alike, like `ADD_PlrStringXY`, probably declare their locals alike.
- Exact in 1.00 proves little for a function that uses `plr`: it is an array there, but a pointer in 1.02-1.04.

Fitting pads in VC4.2, when the source is right:

- The names in front of the game's headers also count modulo 17: some functions only match for a few of the 17
  remainders, whatever comes after the headers. Look for the remainder where every function of the file matches in some
  state before fitting the pads inside the file.
- A function that never matches there may need a few names between the file's own globals.
- Two functions that each match, but never for the same names, need a few between the globals of a header.

## Stack slots

Which local gets which stack slot is not random, and a wrong slot says something about the source. Order the locals like this;
the first is the one nearest `ebp`, or the one at the lowest address in a frame addressed through `esp`:

- **VC5 and VC6**: the smallest declared size first (`char[10]` before `char[11]`), then the most references, then the one that
  reached its number of references first. Every load, store and address counts once, in a loop too;
  `add [x], reg` counts twice. In a frame of more than 128 bytes the most references per byte come first instead.
  Declaration order does not matter.
- **VC4.2**: the most references per byte first at any frame size, a tie going to the one that reached its number last.
  For spilled variables this is right 95 to 97% of the time, and there declaration order can move a slot as well.

So with a frame of the right size but swapped slots, count the references: one of the two variables is read or written
once more or less than in the original, or in another order. Reordering declarations only helps in VC4.2. A
frame of another size is about which variables share a slot, or about a missing or extra local.

The VC6 rule was worked out by the [FHX client decompilation](https://gitlab.com/fhx-public/original-client-decomp/-/blob/main/docs/vc6/frame/slot-order.md).
We tested it on random functions with VC5 RTM, VC5 SP3 and the VC6 RTM and SP3 back ends, where it held every time, and
worked out VC4.2's. The tests did not cover locals of inlined functions, and shared slots only barely. Their
[VC6 rulebook](https://gitlab.com/fhx-public/original-client-decomp/-/blob/main/docs/vc6/README.md) also covers slot sharing, control flow and
registers. It is written for VC6 `/O2` C++, while most of Diablo is `/O1` C from VC4.2 and VC5, so test a rule before relying on it.

## Hidden structure

A function can have the right instructions and still differ in registers because the original had other blocks or variables
that leave no code behind. Before calling it entropy, try:

- `if (x) { A } else { return; }` instead of `if (!x) return; A`.
- A nested `if` instead of one more `&&` term, or the other way round.
- `if (n) x = n; else x = f;` instead of `x = n; if (!x) x = f;`.
- The order of independent assignments. `/O1` reorders independent stores, so several orders can look alike in one version
  and differ in another.
- A local too many or too few: a value held in a local or computed in place, a counter reused as a coordinate, an
  unused local. Stack slots show which variables share a role, so compare those before the registers.
- A local declared at the top of the function instead of in its block, or the other way round: VC4.2 numbers a block's
  locals where they stand in the text, not after the function's own.
- A parameter or local that is signed instead of unsigned, even where nothing compares it.
- Code that was optimised away. A deleted loop or a dead `if` still leaves temporaries behind that change the
  registers after it. A release `assert` in 1.00 to 1.04 is a bare `(exp)`; `((void)0)` gives other code.

Look at the same function in the other versions first. 1.05 (`/O2`) keeps values in registers where the `/O1` builds use
constants, so a block that is invisible in 1.09b can show there as real instructions. The PlayStation symbols list the
original locals of most functions (`psxlocals.py`).

## Matching another build

The order that worked for the last versions:

1. Find the compiler and linker from the PE and Rich headers ([VERSIONS.md](VERSIONS.md#toolchains) has ours), and make a
   comparer config.
2. Fix the real differences: the functions where `rblind.py` isn't 0. Do this before any pads, as every edit makes the
   pads after it stale.
3. Check the locals: the PlayStation symbols, then the stack slots.
4. Use `padscan.py` for the ties. What matches in no state, or in very few, goes back to step 3.
5. Only then the release exe: imports, the order of `.data` and `.bss`, resources, folded functions.

For the last step:

- The code gives the link order of the objects with functions, the addresses in `.data` and `.bss` that of the others.
- The order of libraries on the link line decides the import directory, and an extra or missing import anywhere can reorder
  the import tables.
- LINK 4.20 counts the addresses of the functions it drops in the size of `.reloc`, so that size says how much unused code
  the original had.
- A difference in constants or import tables that the source doesn't explain may come from Wine rather than the compiler
  (see [riivaaja](#riivaaja)).

How the compilers order functions and data is in [VERSIONS.md](VERSIONS.md#how-the-compilers-lay-things-out).
