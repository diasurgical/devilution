"""Set the time stamp of every resource directory in an exe.

LINK 4.20 writes the time of the link into each directory of the .rsrc section (1.09b's linker writes 0), so a
Diablo 1.00 build needs the stamp of the retail link there, as PE_TIMESTAMP does for the header.

MakefileVC runs it for the release build with PE_TIMESTAMP=1:
    python3 tools/rsrc_stamp.py Diablo.exe 0x32c392aa
"""
import struct
import sys


def main():
    path, stamp = sys.argv[1], int(sys.argv[2], 0)
    b = bytearray(open(path, "rb").read())
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    nsec = struct.unpack_from("<H", b, pe + 6)[0]
    opt = pe + 24
    rva = struct.unpack_from("<I", b, opt + 96 + 2 * 8)[0]  # data directory 2: resources
    for i in range(nsec):
        s = opt + struct.unpack_from("<H", b, pe + 20)[0] + 40 * i
        va, size, raw = struct.unpack_from("<I", b, s + 12)[0], *struct.unpack_from("<II", b, s + 16)
        if va <= rva < va + size:
            base = raw + rva - va
            break
    else:
        sys.exit(f"{path}: no resource section")

    def walk(off):
        struct.pack_into("<I", b, base + off + 4, stamp)
        named, ids = struct.unpack_from("<HH", b, base + off + 12)
        for k in range(named + ids):
            target = struct.unpack_from("<I", b, base + off + 16 + 8 * k + 4)[0]
            if target & 0x80000000:
                walk(target & 0x7FFFFFFF)

    walk(0)
    open(path, "wb").write(b)


if __name__ == "__main__":
    main()
