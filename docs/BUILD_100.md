# Building Diablo 1.00

`MakefileVC` builds Diablo 1.00 with its original compiler. The result isn't byte-identical to the retail `Diablo.exe`
yet: 1694 of 1769 (95.8%) functions have retail's code. The known differences in the rest are in registers, operand order and
instruction choice, not in what they do.

| | |
|---|---|
| File | `Diablo.exe`, 827,392 bytes |
| md5 | `6f0c02aaf2b29b1c17947ae15f4b82ee` |
| Linked | 1996-12-27 09:11:07 UTC |

## Toolchain

| Tool | Version | From |
|---|---|---|
| `CL.EXE`, `C1XX.EXE`, `C2.EXE` | 10.20 | Visual C++ 4.2 |
| `LINK.EXE` | 4.20.6164 | Visual C++ 4.2 |
| `LIBCMT.LIB` and the import libraries | | Visual C++ 4.2 |
| `RC.EXE` | 5.00.1641 | Visual C++ 6.0 (the resources come out the same) |
| `IMPLODE.LIB` | md5 `020f66163bbb02638cebd106e7160e55` | PKWARE's Data Compression Library |

Copy `BIN`, `INCLUDE` and `LIB` from the disc's `MSDEV` directory and point `VC42_DIR` at them. `VS6_DIR` is set up as
for [1.09b](BUILD_109b.md#toolchain). Use the plain 4.2 release, not the 4.2b patch.

## Build

```
make -f MakefileVC VERSION=100 \
    VC42_DIR=/path/to/vc42 \
    PKWARE_LIB=/path/to/IMPLODE.LIB \
    PE_TIMESTAMP=1
```

`MAP=1` also writes a link map. Without `PKWARE_LIB` the C version in `3rdParty/PKWare` is linked.

Start from a clean tree (no `*.obj`, `Diablo.pch` or `vc40.*` left over). VC4.2's code depends on what the same compiler
process compiled before and on what is in `vc40.pdb`, so a partial rebuild gives other code than a full one.

The game needs the `storm.dll`, `diabloui.dll` and `DIABDAT.MPQ` of a 1.00 installation.

## How close it is

| | Retail | This build |
|---|---|---|
| Functions with retail's code | 1769 | 1694 |
| `.text` | 0x7a727 | 0x7a6b7 |
| `.rdata` | 0x7ba8 | the same size |
| `.data` | 0x2286d8 | the same size |
| `.idata`, `.rsrc` | 0x17d8, 0x31cc | the same size |

- Every section starts at retail's address; `.reloc` is shorter.
- To compare, use the PDB build and `comparer-config/diablo-1.00.toml`
  ([MATCHING.md](MATCHING.md#comparing-locally)).

## Name padding

VC4.2 chooses operand order, and often registers, by the number of names declared before the ones a function uses,
modulo 32 ([MATCHING.md](MATCHING.md#compiler-entropy)). The original headers declared names that can't be recovered (unused
prototypes, externs of removed code), so the source has `PAD_NAMES` blocks that stand in for them:

```c
#if !defined(SPAWN) && VERSION == 100
PAD_NAMES(stores, 0, 0, 9, 7)
#endif
```

They declare unused names and add no code or data. They say nothing about the original source: a pad only makes up the
count. Any change to a header moves them, so re-check the whole build after one.

## What is left

- Functions with a difference that isn't padding: `LoadGame`, `SaveGame`, `DRLG_L4`, `L4roomGen`, `DRLG_L5`, `L5roomGen`,
  `DRLG_L2PlaceRndSet`, `CheckCursMove`, `CheckInvPaste`, `DoLighting`, `OperateShrine`, `ParseCmd`,
  `CelDrawLightRed` and `TownBarOwner`.
- The order of a few variables in debug.cpp and gendung.cpp.
- The order of the KERNEL32 and USER32 imports.
