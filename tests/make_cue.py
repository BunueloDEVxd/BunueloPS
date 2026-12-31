#!/usr/bin/env python3
"""Convert our test ISO data to Mode 2 Form 1 sectors for a BIN/CUE test.
EDC/ECC padding is zero: for emulator testing only; not a mastering tool."""
import sys
from pathlib import Path
def bcd(n):return (n//10<<4)|(n%10)
iso=Path(sys.argv[1]).read_bytes()
base=Path(sys.argv[2])
data=bytearray()
for i in range(len(iso)//2048):
    f=i+150
    header=bytes([0]+[255]*10+[0,bcd(f//4500),bcd(f//75%60),bcd(f%75),2])
    data+=header+b'\x00\x00\x08\x00'*2+iso[i*2048:(i+1)*2048]+bytes(280)
base.with_suffix('.bin').write_bytes(data)
base.with_suffix('.cue').write_text(f'FILE "{base.name}.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
