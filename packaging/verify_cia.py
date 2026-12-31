#!/usr/bin/env python3
"""Structural check for this uncompressed, single-content, homebrew CIA.
Checks bytes and hashes, not retail signatures or runtime compatibility.
Usage: verify_cia.py CIA ELF SMDH BANNER
"""
import hashlib
import struct
import sys
from pathlib import Path

TITLE = 0x000400000F5B5000
def require(ok, msg):
    if not ok:
        raise ValueError(msg)
def align(x, a):
    return (x + a - 1) & ~(a - 1)
def sha(b):
    return hashlib.sha256(b).digest()

def verify(cia, elf, icon, banner):
    h, typ, ver, cert, tik, tmd, meta, size = struct.unpack_from("<IHHIIIIQ", cia)
    require(h == 0x2020 and typ == 0 and ver == 0, "CIA header")
    require(cia[0x20] == 0x80 and not any(cia[0x21:h]), "single content index 0")
    cert_off = align(h, 64)
    tik_off = align(cert_off + cert, 64)
    tmd_off = align(tik_off + tik, 64)
    off = align(tmd_off + tmd, 64)
    meta_off = align(off + size, 64)
    require(meta_off + meta == len(cia), "CIA bounds")
    require(cia[tmd_off:tmd_off+4] == b'\x00\x01\x00\x04', "TMD type")
    require(struct.unpack_from(">Q", cia, tmd_off+0x18c)[0] == TITLE, "TMD title")
    require(struct.unpack_from(">HH", cia, tmd_off+0x1dc) == (1028, 1), "TMD version and count")
    require(struct.unpack_from(">Q", cia, tik_off+0x1dc)[0] == TITLE, "ticket title")
    n = cia[off:off+size]
    require(sha(n) == cia[tmd_off+tmd-32:tmd_off+tmd], "TMD content hash")
    require(struct.unpack_from(">Q", cia,tmd_off+tmd-40)[0] == size, "TMD content size")
    require(n[0x100:0x104] == b"NCCH", "NCCH magic")
    require(struct.unpack_from("<Q", n,0x108)[0] == TITLE and struct.unpack_from("<Q",n,0x118)[0] == TITLE, "NCCH IDs")
    require(n[0x18f] & 4 != 0, "unencrypted NCCH")
    unit = 512 << n[0x18e]
    require(struct.unpack_from("<I",n,0x104)[0]*unit == size, "NCCH size")
    exhdr_size = struct.unpack_from("<I",n,0x180)[0]
    require(sha(n[0x200:0x200+exhdr_size]) == n[0x160:0x180], "exheader hash")
    require(n[0x20d]&1 == 0, "uncompressed code flag")
    # Both ARM11 kernel capability sets: actual exheader and signed descriptor.
    # Type 0xF0..0xF7 encodes groups of 24 SVC IDs; reject custom IDs.
    for caps_off in (0x570,0x970):
        svcs=set()
        for cap in struct.unpack_from("<28I",n,caps_off):
            if cap & 0xf8000000 == 0xf0000000:
                group=(cap>>24)&7
                svcs.update(group*24+b for b in range(24) if cap & (1<<b))
        require(0x92 not in svcs and 0x94 not in svcs and all(v<0x80 for v in svcs),
                "no custom SVC permissions")
        require({1,2,0x70,0x7d}.issubset(svcs),"expected memory SVC permissions")
    print("ExHeader SVC capability lists: PASS (no 0x92/0x94)")

    lo, ls = struct.unpack_from("<II",n,0x198)
    require(sha(n[lo*unit:(lo+ls)*unit]) == n[0x130:0x150], "logo hash")
    require(struct.unpack_from("<II",n,0x1b0) == (0,0), "no RomFS")
    eo, es, eh = struct.unpack_from("<III",n,0x1a0)
    ex = n[eo*unit:(eo+es)*unit]
    require(sha(ex[:eh*unit]) == n[0x1c0:0x1e0], "ExeFS superblock hash")
    files = {}
    for i in range(8):
        name, o, z = struct.unpack_from("<8sII",ex,i*16)
        if not z:
            continue
        name = name.rstrip(b"\0").decode("ascii")
        require(name not in files and 512+o+z <= len(ex), "ExeFS bounds")
        part = ex[512+o:512+o+z]
        require(sha(part) == ex[0x1e0-i*32:0x200-i*32], "ExeFS hash: "+name)
        files[name] = part
    require(set(files) == {".code","banner","icon"}, "ExeFS files")
    require(files["banner"] == banner and files["icon"] == icon, "original banner/SMDH bytes")
    require(elf[:6] == b"\x7fELF\x01\x01" and struct.unpack_from("<I",elf,24)[0]==0x100000, "ARM ELF entry")
    ph = struct.unpack_from("<I",elf,28)[0]
    phs, phn = struct.unpack_from("<HH",elf,42)
    segments = []
    for i in range(phn):
        ptype,o,va,pa,fs,ms,flags,al = struct.unpack_from("<8I",elf,ph+i*phs)
        if ptype == 1:
            segments.append((va,fs,ms,flags,elf[o:o+fs]))
    require(len(segments)==3 and [x[3] for x in segments]==[5,4,6], "ELF RX/R/RW layout")
    code = bytearray()
    for pos, (va,fs,ms,flags,b) in zip((0x210,0x220,0x230),segments):
        addr,pages,filesize = struct.unpack_from("<III",n,pos)
        require((addr,pages,filesize)==(va,align(fs,4096)//4096,fs), "exheader segment layout")
        code += b + bytes(align(fs,4096)-fs)
    require(struct.unpack_from("<I",n,0x23c)[0] == segments[-1][2]-segments[-1][1], "BSS size")
    require(files[".code"] == code, "ELF PT_LOAD byte equivalence")
    require(struct.unpack_from("<I",n,0x21c)[0] == 0x100000, "1 MiB stack")
    print(f"CIA structure, TMD/NCCH/ExeFS hashes, ELF load bytes, BSS/stack, banner/icon: PASS; Title ID {TITLE:016X}; version 1028 (1.1)")
    print("Not validated: installation, firmware signatures, HOME banner playback, JIT/DSP on physical console.")

if __name__=="__main__":
    if len(sys.argv)!=5:
        sys.exit(__doc__)
    verify(*(Path(p).read_bytes() for p in sys.argv[1:]))
