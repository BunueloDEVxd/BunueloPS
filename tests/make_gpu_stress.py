#!/usr/bin/env python3
"""Original PS-X EXE: solid, indexed textured and gouraud geometry."""
import struct,sys
from pathlib import Path
depth8="8bpp" in sys.argv[2:]
cache_stress="cache" in sys.argv[2:]
flat_stress="flat" in sys.argv[2:]
pica_stress="pica" in sys.argv[2:]
raw_stress="raw" in sys.argv[2:]
blend_only=next((int(arg[-1]) for arg in sys.argv[2:] if arg in ("blend1","blend2","blend3")),0)
tpage=10|(0x80 if depth8 else 0)
words=[0x3c081f80,0x35081810,0x25090004]
def write(reg,value):
    words.extend([0x3c0a0000|(value>>16),0x354a0000|(value&0xffff),0xac0a0000|(reg<<21)])
def gp(*values):
    for v in values:write(8,v)
def pos(x,y):return x|(y<<16)
for v in (0,0x03000000,0x08000001,0x05000000,0x06c60260,0x07042018):write(9,v)
gp(0xe1000000|tpage,0xe3000000,0xe4000000|319|(239<<10),0xe5000000,0xe6000000)
# 16-entry CLUT at x=768 and 16x16 indexed texture at x=640
gp(0xa0000000,pos(768,0),pos(256 if depth8 else 16,1))
colors=[0,0x001f,0x03e0,0x7c00,0x4210,0x7fff,0x03ff,0x7fe0]*2
if blend_only or raw_stress: colors=[0,0x801f,0x03e0,0xfc00,0x4210,0xffff,0x03ff,0xffe0]*2
if depth8:colors*=16
gp(*[colors[i]|(colors[i+1]<<16) for i in range(0,len(colors),2)])
gp(0xa0000000,pos(640,0),pos(8 if depth8 else 4,16))
gp(*([0x01020304,0x05060701]*32 if depth8 else [0x12345671,0x76543217]*16))
words += [0x3c0b1f80,0x356b1070]
draw=len(words)
# two background blocks, flat indexed triangle and Gouraud textured quad
gp(0x020000ff,pos(0,0),pos(320,240),0x0200ff00,pos(0,0),pos(32,240))
if pica_stress:
    gp(0x600000ff,pos(20,20),pos(100,100),
       0x6100ff00,pos(80,60),pos(100,90),
       0x60ff0000,pos(150,70),pos(128,128))
    # Clipping, mask and blending must stay exact.
    gp(0x60ff00ff,pos(0xfff0,25),pos(100,80),
       0xe6000001,0x60ffffff,pos(60,60),pos(100,100),
       0xe6000002,0x6000ff00,pos(50,50),pos(100,100),
       0xe6000000,0x6200ffff,pos(20,100),pos(100,100))
elif raw_stress:
    # Raw 4bpp: horizontal and slanted UV, reversed/wrapping increments,
    # texture windows, transparent texels, high-bit colors, mask fallback.
    def tri(x,y,coords,uvs,opcode=0x25000000):
        a,b,c=[(u|(v<<8)) for u,v in uvs]
        gp(opcode,pos(x,y),a|(48<<16),pos(x+coords[0],y+coords[1]),b|(tpage<<16),
           pos(x+coords[2],y+coords[3]),c)
    tri(35,12,(101,0,0,70),[(0,0),(15,0),(0,15)])
    tri(150,12,(120,20,3,90),[(15,15),(0,0),(15,0)])
    tri(39,100,(100,7,0,100),[(255,1),(0,10),(20,255)])
    gp(0xe2000000|30|(30<<5))
    tri(150,110,(130,0,0,100),[(255,255),(0,0),(0,255)])
    gp(0xe2000000)
    gp(0xe6000001)
    tri(35,20,(60,0,0,70),[(0,0),(15,0),(0,15)])
    gp(0xe6000002)
    tri(41,24,(85,1,2,70),[(15,0),(0,15),(0,0)])
    gp(0xe6000000)
    tri(120,90,(90,0,0,85),[(0,0),(15,0),(0,15)],0x27000000)
elif flat_stress:
    # Flat opaque spans, mask writes, mask-protected overlap, blended fallback.
    for i in range(12):
        x=33+i*19
        gp(0x2000ff00,pos(x,15),pos(x+17,15),pos(x+3,115))
    gp(0xe6000001,0x280000ff,pos(41,120),pos(219,120),pos(41,193),pos(219,193))
    gp(0xe6000002,0x2000ff00,pos(21,140),pos(270,140),pos(120,220))
    gp(0xe6000000,0x2200ffff,pos(31,60),pos(233,60),pos(131,199))
elif blend_only:
    # Only the newly supported shaded semitransparent driver is eligible.
    # Both STP-set and opaque entries, transparent zero and overlap.
    bt=tpage|(blend_only<<5)
    gp(0x26c0a090,pos(40,24),48<<16,pos(180,24),(bt<<16)|15,pos(40,120),15<<8)
    gp(0x26a0c0d0,pos(70,48),48<<16,pos(260,48),(bt<<16)|15,pos(70,200),15<<8)
else:
    gp(0x24c0a090,pos(40,24),48<<16,pos(180,24),(tpage<<16)|15,pos(40,120),15<<8)
    gp(0x3c808080,pos(100,115),48<<16,0x00e09060,pos(295,115),(tpage<<16)|15,
       0x0060c090,pos(100,225),15<<8,0x009060c0,pos(295,225),0x0f0f)
    gp(0x24010101,pos(40,120),48<<16,pos(96,120),(tpage<<16)|15,pos(40,225),15<<8)
if cache_stress:
    # Repeated raw sprites, transparent index 0, different destination positions.
    # First restore texture/palette, then change each independently, then draw
    # identical keys to verify the cache cannot serve old content.
    def sprite(x,y,uv=0):
        gp(0x65ffffff,pos(x,y),(48<<16)|uv,pos(16,16))
    gp(0xa0000000,pos(768,0),pos(2,1),0x001f0000)
    gp(0xa0000000,pos(640,0),pos(2,1),0x01020300 if depth8 else 0x12345071)
    for x in (200,220,240,260):sprite(x,8)
    gp(0xa0000000,pos(768,0),pos(2,1),0x7c000000)
    gp(0x24c0a090,pos(40,24),48<<16,pos(180,24),(tpage<<16)|15,pos(40,120),15<<8)
    for x in (200,220,240):sprite(x,28)
    gp(0xa0000000,pos(640,0),pos(2,1),0x02010300 if depth8 else 0x76543021)
    for x in (200,220,240):sprite(x,48)
    # Drawing onto its own texture and CLUT is not safe for caching. Expand
    # drawing bounds temporarily, exercise fallback, then restore.
    gp(0xe4000000|1023|(239<<10))
    sprite(640,0)
    sprite(768,0)
    gp(0xe4000000|319|(239<<10))
wait=len(words)
words += [0x8d6c0000,0,0x318c0001]
def branch(op,target):words.extend([op|((target-len(words)-1)&0xffff),0])
branch(0x11800000,wait)
words += [0xad600000]
branch(0x10000000,draw)
payload=struct.pack('<%dI'%len(words),*words)
payload=payload.ljust((len(payload)+2047)//2048*2048,b'\0')
hdr=bytearray(2048);hdr[:8]=b'PS-X EXE'
for off,val in [(0x10,0x80010000),(0x18,0x80010000),(0x1c,len(payload)),(0x30,0x801fff00)]:struct.pack_into('<I',hdr,off,val)
Path(sys.argv[1]).write_bytes(hdr+payload)
