# Building a byte-identical Diablo 1.09b

The release build of `MakefileVC` reproduces the retail Diablo 1.09b `Diablo.exe` byte for byte, given the
original toolchain and three [libraries](#libraries).

| | |
|---|---|
| File | `Diablo.exe`, 757,760 bytes |
| md5 | `da62d5cd8bd71a0b66e6d4ef7a111233` |

Without the three libraries the build still works, but differs from retail (see [Build options](#build-options)).
Diablo 1.09 builds byte-identical the same way, with newer DirectX headers ([Diablo 1.09](#diablo-109)), and so do
Spawn 1.09b and Spawn 1.09 ([Spawn](#spawn-109b-and-109)). Hellfire 1.01 is byte-identical too; for
Diablo 1.00 see [BUILD_100.md](BUILD_100.md).

## Toolchain

1.09b was compiled by Visual C++ 5.0 SP3's C++ front end with Visual C++ 6.0 Processor Pack's code generator,
and linked by Visual C++ 5.0 SP3's linker. `MakefileVC` drives all of it through VC6's `CL.EXE` (`/Bx` selects
VC5's front end).

| Tool | Version | From |
|---|---|---|
| `CL.EXE`, `RC.EXE` | 12.00.8804, 5.00.1641 | Visual C++ 6.0, Service Pack 5 |
| `C2.DLL` (code generator) | 13.00.9044 | Visual C++ 6.0 Processor Pack (needs SP5) |
| `ML.EXE` (assembler) | 6.15.8803 | Visual C++ 6.0 Processor Pack |
| `C1XX.DLL` (C++ front end) | 11.00.7303 | Visual C++ 5.0, Service Pack 3 |
| `LINK.EXE` | 5.10.7303 | Visual C++ 5.0, Service Pack 3 |
| `MSPDB50.DLL`, `MSDIS100.DLL` | 5.00.7113 | Visual C++ 5.0, Service Pack 3 |
| VC5 `include/` and `lib/` (LIBCMT) | SP3 | Visual C++ 5.0, Service Pack 3 |

`MakefileVC` expects the VC6 tree in `VS6_DIR` (default `~/VS6`, holding `VC98/` and `Common/`) and VC5's `VC`
directory in `VC5_DIR` (default `~/DevStudio_5.10/VC`). On Linux everything runs under Wine; the notes at the top
of `MakefileVC` list the DLLs a copied ("portable") installation needs.

The release build also needs **python3**: `tools/render_asm.py` turns the compiler's listings of `render.cpp`
into the assembler source of 1.09b's renderer (an assembled object in the original). Without python3 the build
compiles `render.cpp` instead, which runs the same but is not byte-identical.

## Libraries

### 1. Visual C++ 5.0's `MSVCRT.DLL`

| File | Version | md5 |
|---|---|---|
| `MSVCRT.DLL` | 5.00.7022 | `2ed73c4f9be8e3866693ec6aff06f26a` |

In `VC/REDIST` on the Visual C++ 5.0 / Visual Studio 97 discs. LINK 5.10 orders the import tables and picks which
copy of identical functions to keep using `qsort` from the C runtime it runs against. That `qsort` is not stable,
and Wine's own `msvcrt` sorts differently, so the linker has to run next to this DLL (`MakefileVC` copies the
linker into `vc5link/` and points Wine at the native DLL).

### 2. Win32 import libraries from the Platform SDK, November 2000

1.09b links import libraries built by LIB 5.12.9049. The ones that match, including the SHELL32 import hints,
come from the **Microsoft Platform SDK, November 2000 Edition** (MSDN disc 0004, January 2001 CD; ISO md5
`3cddc1a7af137587756d08e6eca25fcd`). All six are in one cab on that disc:

```
7z x Platform_SDK.iso Setup/psdk-common.15.cab
7z e -osdk-lib Setup/psdk-common.15.cab '*_Lib.95CE7D*'
```

The cab holds several versions of each library; the ones needed are the `95CE7D…` set. Rename them:

| Name in the cab | Rename to | md5 |
|---|---|---|
| `Kernel32_Lib.95CE7DC8_A68D_11D2_A852_00C04FC2A854` | `kernel32.lib` | `4bdeaf8e3e04875fe0fdd60904ef3d06` |
| `User32_Lib.95CE7DF8_A68D_11D2_A852_00C04FC2A854` | `user32.lib` | `f167e58bc08a058455d2c605d90f9ee2` |
| `Gdi32_Lib.95CE7DBE_A68D_11D2_A852_00C04FC2A854` | `gdi32.lib` | `1d590a6aed818b0dac21c92f6e96d025` |
| `AdvAPI32_Lib.95CE7DB4_A68D_11D2_A852_00C04FC2A854` | `advapi32.lib` | `b428b7215033ef4681033140d76ba7e0` |
| `Shell32_Lib.95CE7DF1_A68D_11D2_A852_00C04FC2A854` | `shell32.lib` | `273a8f9f47ae55be2070deada9a5ff00` |
| `Version_Lib.95CE7DFC_A68D_11D2_A852_00C04FC2A854` | `version.lib` | `f05052fd9e7df3fc6856c25f17632f5a` |

### 3. PKWARE's `IMPLODE.LIB`

| File | md5 |
|---|---|
| `IMPLODE.LIB` | `020f66163bbb02638cebd106e7160e55` |

1.09b links PKWARE's Data Compression Library instead of the C version in `3rdParty/PKWare`.

## Build

From a clean checkout:

```
make -f MakefileVC \
    MSVCRT_DIR=/path/to/dir/with/MSVCRT.DLL \
    SDK_LIB_DIR=/path/to/sdk-lib \
    PKWARE_LIB=/path/to/IMPLODE.LIB \
    PE_TIMESTAMP=1
md5sum Diablo.exe
```

Start from a clean tree (no `*.obj`, `Diablo.pch`, `vc50.*`/`vc60.*` left over): the comparisons above were made
with fresh builds, and `MakefileVC` reproduces the order in which 1.09b's objects were compiled.

### Build options

| Option | Effect | Without it |
|---|---|---|
| `MSVCRT_DIR` | runs the linker against VC5's `MSVCRT.DLL` | import tables and folded functions differ |
| `SDK_LIB_DIR` | links the Platform SDK import libraries | VC5's own libraries: import tables differ |
| `PKWARE_LIB` | links `IMPLODE.LIB` | links `3rdParty/PKWare` |
| `PE_TIMESTAMP=1` | writes 1.09b's link time (2001-05-18 23:10:56 UTC) into the header | the current time |
| `MAP=1` | also writes a link map, `Diablo.map` (the exe is unchanged) | |
| `PYTHON` | the python3 interpreter for `tools/render_asm.py` (default `python3`) | |

## Diablo 1.09

| | |
|---|---|
| File | `Diablo.exe`, 757,760 bytes |
| md5 | `0d1a2b10f8b7fc1a388109bd8abf05d1` |

Retail 1.09 and 1.09b differ in 26 bytes: the link time, the version resource, and the size of `DSBUFFERDESC`
in `sound_CreateSoundBuffer` and `sound_create_primary_buffer` (0x24 bytes in the DirectX 8 `dsound.h`, 0x14 in
VC5's). The compilers, the objects and the code are otherwise the same, so 1.09 builds with the 1.09b options plus:

```
make -f MakefileVC VERSION=109 SDK_INC_DIR=/path/to/dx-include ...
```

`SDK_INC_DIR` must hold the `dsound.h` of the DirectX 8.0 SDK and a DirectX 7 `ddraw.h`. Both count: VC5's register
allocation depends on how many names are declared before the globals a function uses, modulo 64
([MATCHING.md](MATCHING.md#compiler-entropy)).

`dsound.h` is in the DirectX 8.0 SDK (`dx8sdk.exe`, md5 `9106e17618a531ca9ec2533984fd1c78`), `ddraw.h` on the same
Platform SDK disc as the [import libraries](#2-win32-import-libraries-from-the-platform-sdk-november-2000):

```
7z e -osdk-inc dx8sdk.exe include/dsound.h
7z x Platform_SDK.iso Setup/psdk-common.11.cab
7z e -osdk-inc Setup/psdk-common.11.cab 'ddraw_h.957644AC*'
mv sdk-inc/ddraw_h.957644AC_A68D_11D2_A852_00C04FC2A854 sdk-inc/ddraw.h
```

| File | md5 |
|---|---|
| `dsound.h` (DirectX 8.0 SDK) | `42ea18db6e037a39caa96498109a8340` |
| `ddraw.h` (Platform SDK November 2000, DirectX 7) | `c5d598e2a9849fb4ecabde43f05e4934` |

## Spawn 1.09b and 1.09

| | Spawn 1.09b | Spawn 1.09 |
|---|---|---|
| File | `Diablo.exe`, 627,200 bytes | `Diablo.exe`, 627,200 bytes |
| md5 | `93f09fb1f796d8370fde4d9665e70b74` | `922e23864c4659856bb146a8fb6ae50d` |

The shareware builds use the same compilers, libraries and options; add `SPAWN=1` (and for 1.09 the same
`VERSION=109 SDK_INC_DIR=...` as [Diablo 1.09](#diablo-109)):

```
make -f MakefileVC SPAWN=1 ...
make -f MakefileVC SPAWN=1 VERSION=109 SDK_INC_DIR=/path/to/dx-include ...
```

## Keeping it byte-identical

The linker folds identical functions into one copy, and which copy it keeps depends on every function it sees,
including unused ones the linker then drops. LINK sorts all candidates by size (and relocation count) with the C
runtime's `qsort`, which is not stable, and keeps the first of each identical set in the sorted order; where each
function lands depends on all the others. The unused functions at the end of `appfat.cpp` stand in for unknown
unused code of the original build: their count and sizes pick the copies retail kept. Diablo and Spawn have their
own set. Adding or removing any function, or changing a function's size, can change which copies are kept;
if the md5 stops matching after a change that should not affect the code, suspect the folding first.
