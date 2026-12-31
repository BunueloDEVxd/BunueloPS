#!/usr/bin/env python3
"""Original PS-X EXE that alternates red and green every 30 VBlanks."""
import struct,sys
from pathlib import Path
hires=len(sys.argv)>2 and sys.argv[2]=="hires"
words=[0x3c081f80,0x35081810,0x25090004]
def write(reg,value):
    words.extend([0x3c0a0000|(value>>16),0x354a0000|(value&0xffff),0xac0a0000|(reg<<21)])
for v in (0x00000000,0x03000000,(0x08000002 if hires else 0x08000001),0x05000000,0x06c60260,0x07042018):
    write(9,v)
words += [0x3c0b1f80,0x356b1070,0x3c0d0200,0x35ad00ff,0x3418ffff]
draw=len(words)
words += [0xad0d0000,0xad000000,0x3c0a00f0,(0x354a0200 if hires else 0x354a0140),0xad0a0000,0x240e001e]
wait=len(words)
words += [0x8d6c0000,0,0x318c0001]
def branch(op,target):
    words.extend([op|((target-len(words)-1)&0xffff),0])
branch(0x11800000,wait)
words += [0xad600000,0x25ceffff]
branch(0x15c00000,wait)
words += [0x01b86826] # xor t5,t5,t8
branch(0x10000000,draw)
payload=struct.pack('<%dI'%len(words),*words).ljust(2048,b'\0')
header=bytearray(2048);header[:8]=b'PS-X EXE'
for off,val in [(0x10,0x80010000),(0x18,0x80010000),(0x1c,len(payload)),(0x30,0x801fff00)]:
    struct.pack_into('<I',header,off,val)
Path(sys.argv[1]).write_bytes(header+payload)
