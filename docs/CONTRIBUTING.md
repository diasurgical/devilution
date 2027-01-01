# Contribution Guide

This guide outlines useful resources, tools and processes for contribution to
Devilution.

## Code style guide

[The code style guide](https://github.com/diasurgical/devilution/wiki/Code-Style) is evolving with the project.

## Useful Repos

* [diasurgical/scalpel](https://github.com/diasurgical/scalpel) - uploaded .SYM files from each release of Diablo 1 on Playstation
* [diasurgical/devilution-comparer](https://github.com/diasurgical/devilution-comparer) - small helper tool to aid comparing functions between devilution and the original binary
* [diasurgical/riivaaja](https://github.com/diasurgical/riivaaja) - the build environment with the original toolchains
* [isledecomp/reccmp](https://github.com/isledecomp/reccmp) - a stricter comparer (call targets, jump tables, data)
* [original-client-decomp](https://gitlab.com/fhx-public/original-client-decomp/-/tree/main/docs/vc6) - how Visual C++ 6 generates code, from another matching decompilation
* [sanctuary/notes](https://github.com/sanctuary/notes) - documented Windows-specific Diablo code
* [sanctuary/psx](https://github.com/sanctuary/psx) - .SYM files converted to C headers

## Software and Utils

* A clean installation of Diablo patched to version 1.09b (Diablo.exe), or the version you work on ([VERSIONS.md](VERSIONS.md) lists their md5s)
* Download IDA (Interactive Disassembler) [Hex-Rays](https://www.hex-rays.com/products/ida/support/download_freeware.shtml)
* Download IDC script from sanctuary/notes repository: [notes.idc](http://sanctuary.github.io/notes/notes.idc)

## How To...

Described below are steps for using the IDA and SYM files to reverse the Diablo
source.

### Understanding Devilution and Sanctuary Notes

Both Devilution and the Sanctuary Notes repo have the intended aim to get as
close as possible to document the original game. Devilution is closer in the
sense that the same names have been used for functions as based on the SYM
debug info. The notes repo has tried to use consistent naming for functions,
e.g. prefix with source file name.

See for instance [drlg_l1_load_dun](http://sanctuary.github.io/notes/#function/drlg_l1_load_dun),
which is defined in `drlg_l1.cpp`. This function has the PSX signature
`void LoadL1Dungeon__FPcii(char *sFileName, int vx, int vy)`, but is documented
in the Sanctuary Notes repo as follows for consistency:

```cpp
/// address: 0x40AE79
///
/// drlg_l1_load_dun loads tile IDs, monsters and objects from the given
/// dungeon file.
///
/// PSX ref: 0x8013CF64
/// PSX def: void LoadL1Dungeon__FPcii(char *sFileName, int vx, int vy)
void __fastcall drlg_l1_load_dun(char *dun_path, int view_x, int view_y);
```

### Interactive Disassembler Usage

* Open the `Diablo.exe` (version 1.09b in IDA) and wait for it to finish
  analysis
  * Open as "Portable Executable"
  * Processor type i386 (80386)
* Run the IDC script in IDA on the fresh IDB database to import names for
  variables and functions, type definitions, etc. (Note: run the IDC script
  **only** on new IDB databases as it removes all variable names before adding new
  ones.); for more info, see [#79 (comment)](https://github.com/diasurgical/devilution/pull/79#issuecomment-400536087)
* Example: search for `drlg_l1_load_dun`
  * Starting memory address `0x40AE79`
  * Function name `drlg_l1_load_dun`
  * Function arguments `(char *dun_path, int view_x, int view_y)`
  * #TODO what else can be inferred from below?

```asm
; drlg_l1_load_dun loads tile IDs, monsters and objects from the given
; dungeon file.
; Attributes: bp-based frame

; void __fastcall drlg_l1_load_dun(char *dun_path, int view_x, int view_y)
drlg_l1_load_dun proc near

var_C= dword ptr -0Ch
var_8= dword ptr -8
var_4= dword ptr -4
view_y= dword ptr  8

push    ebp
mov     ebp, esp
sub     esp, 0Ch
push    ebx
push    esi
push    edi
push    10h
pop     eax
mov     [ebp+var_C], edx
push    60h
mov     dword_5D2458, eax
mov     dword_5D245C, eax
pop     eax
mov     esi, ecx
mov     dword_5CF328, eax
mov     dword_5CF32C, eax
call    gendung_init_transparency
xor     edx, edx        ; size
mov     ecx, esi        ; file_path
call    engine_mem_load_file
mov     esi, eax
xor     ecx, ecx
```

### About the SYM

The [diasurgical/scalpel](https://github.com/diasurgical/scalpel) repository includes a copy of a symbolic file that was
accidentally left on the Japanese release of Diablo on Playstation 1. The CD
contained debug information in a .SYM file, the format of which has been
reversed, so we can recover type information, variable names, etc, for the PSX
release.

* Download and open [jap_05291998.out](https://raw.githubusercontent.com/diasurgical/scalpel/master/psx/symbols/jap_05291998.out)
* Example: search for `LoadL1Dungeon__FPcii`
  * Starting memory address `0x8013CF64`
  * Function name `LoadL1Dungeon`
  * Function arguments `(*char sFilename, int vx, int, vy)`
  * #TODO what else can be inferred from below?

```
135ea8: $8013cf64 8c Function_start
    fp = 29
    fsize = 48
    retreg = 31
    mask = $80070000
    maskoffs = -4
    line = 905
    file = C:\diabpsx\SOURCE\DRLG_L1.CPP
    name = LoadL1Dungeon__FPcii
135ef4: $00000010 94 Def class REGPARM type PTR CHAR size 0 name sFileName
135f0b: $00000011 94 Def class REGPARM type INT size 0 name vx
135f1b: $00000012 94 Def class REGPARM type INT size 0 name vy
135f2b: $8013cf64 90 Block_start  line = 1
135f34: $00000005 94 Def class REG type INT size 0 name i
135f43: $00000007 94 Def class REG type INT size 0 name j
135f52: $0000000b 94 Def class REG type INT size 0 name rw
135f62: $0000000c 94 Def class REG type INT size 0 name rh
135f72: $00000010 94 Def class REG type PTR UCHAR size 0 name pLevelMap
135f89: $00000008 94 Def class REG type PTR UCHAR size 0 name lm
135f99: $8013d0c4 90 Block_start  line = 44
135fa2: $8013d11c 92 Block_end  line = 60
135fab: $8013d11c 92 Block_end  line = 60
135fb4: $8013d138 8e Function_end
```

## Comparing a function with the original exe

The build environment is [diasurgical/riivaaja](https://github.com/diasurgical/riivaaja): an image with Wine
and make, plus a bundle with the original toolchains and the retail executables. Its README shows how to
build any version, with or without Docker.

Build with a PDB, then compare with
[devilution-comparer](https://github.com/diasurgical/devilution-comparer):

```
make -f MakefileVC MAKE_BUILD=pdb            # plus VERSION=..., SPAWN=1, HELLFIRE=101 for other versions
cp comparer-config/diablo.toml /path/to/devilution-comparer/comparer-config.toml
devilution-comparer diablo-1.09b.exe Diablo.exe InitMonsterTRN
diff -u orig.asm compare.asm
```

`comparer-config/` has a config per version (`diablo-1.04.toml`, `hellfire-1.00.toml`, ...). Add
`--no-mem-disp` for a cleaner output that hides stack and struct offsets, and `-w` to watch the build
directory for changes. Versions before 1.08 need the exe padded first (see [MATCHING.md](MATCHING.md#ci)).

CI builds every version and posts a score per version on every push to this repository.
[MATCHING.md](MATCHING.md) explains the whole setup and how to change the code without breaking a build;
[VERSIONS.md](VERSIONS.md) has the facts about each version.

## What gets accepted

- Changes that make the code clearer or document the original better. Every version builds byte-identical to
  retail and has to stay that way (see [Changing the code](MATCHING.md#changing-the-code)).
- `// BUGFIX: <what goes wrong>` with the fix ("should be `x`, was `y`", or the corrected line commented out
  underneath) for behaviour bugs of the original, including latent ones no caller triggers (say so).
  `// CODEFIX:` for code that is redundant or clumsy without a behavioural effect. The code lines stay as
  they were; a note about one build goes in that build's `#if` branch or says so.
- Behaviour fixes, quality-of-life changes and ports belong in
  [DevilutionX](https://github.com/diasurgical/devilutionX).
- Source files are CRLF.
