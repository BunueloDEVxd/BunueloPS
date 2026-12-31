#!/usr/bin/env python3
"""Minimal ISO 9660 image with original demo EXE and SYSTEM.CNF."""
import struct, sys
from pathlib import Path
def both16(n): return struct.pack('<H',n)+struct.pack('>H',n)
def both32(n): return struct.pack('<I',n)+struct.pack('>I',n)
def record(name, sector, size, directory=False):
    n=len(name); length=33+n+(0 if n%2 else 1)
    out=bytearray(length);out[0]=length
    out[2:10]=both32(sector);out[10:18]=both32(size)
    out[18:25]=bytes([126,12,23,0,0,0,0]);out[25]=2 if directory else 0
    out[28:32]=both16(1);out[32]=n;out[33:33+n]=name
    return out
exe=Path(sys.argv[1]).read_bytes()
cnf=b'BOOT = cdrom:\\DEMO.EXE;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n'
sectors=24+(len(exe)+2047)//2048
img=bytearray(sectors*2048)
def put(sec,data): img[sec*2048:sec*2048+len(data)]=data
pvd=bytearray(2048);pvd[:7]=b'\x01CD001\x01'
pvd[8:40]=b'PLAYSTATION'.ljust(32,b' ');pvd[40:72]=b'OLDPSX_DEMO'.ljust(32,b' ')
pvd[80:88]=both32(sectors);pvd[120:124]=both16(1);pvd[124:128]=both16(1)
pvd[128:132]=both16(2048);pvd[132:140]=both32(10)
pvd[140:144]=struct.pack('<I',18);pvd[148:152]=struct.pack('>I',19)
pvd[156:190]=record(b'\0',20,2048,True);pvd[881]=1
put(16,pvd);put(17,b'\xffCD001\x01')
put(18,b'\x01\x00'+struct.pack('<IH',20,1)+b'\x00\x00')
put(19,b'\x01\x00'+struct.pack('>IH',20,1)+b'\x00\x00')
put(20,record(b'\0',20,2048,True)+record(b'\1',20,2048,True)
    +record(b'SYSTEM.CNF;1',21,len(cnf))+record(b'DEMO.EXE;1',22,len(exe)))
put(21,cnf);put(22,exe)
Path(sys.argv[2]).write_bytes(img)
