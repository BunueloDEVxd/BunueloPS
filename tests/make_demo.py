#!/usr/bin/env python3
"""Generate an original tiny PS-X EXE: fill VRAM red, enable display, loop."""
import struct, sys
from pathlib import Path
# MIPS I instructions assembled directly. t0=GP0, t1=GP1, t2=command value.
words=[0x3c081f80,0x35081810,0x25090004]
def write(reg, value):
    words.extend([0x3c0a0000|(value>>16),0x354a0000|(value&0xffff),0xac0a0000|(reg<<21)])
write(9,0x00000000) # reset GPU
write(9,0x03000000) # enable display
write(9,0x08000001) # 320px, NTSC
write(9,0x05000000) # VRAM start
write(9,0x06c60260) # horizontal display range
write(9,0x07042018) # vertical range
write(8,0x020000ff) # red fill
write(8,0x00000000)
write(8,0x00f00140) # 320x240
words.extend([0x1000ffff,0]) # branch to itself
payload=struct.pack('<%dI'%len(words),*words).ljust(2048,b'\0')
header=bytearray(2048)
header[:8]=b'PS-X EXE'
for offset,value in [(0x10,0x80010000),(0x18,0x80010000),(0x1c,len(payload)),(0x30,0x801fff00)]:
    struct.pack_into('<I',header,offset,value)
Path(sys.argv[1] if len(sys.argv)>1 else 'demo.exe').write_bytes(header+payload)
