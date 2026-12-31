#!/usr/bin/env python3
"""Use bannertool's canonical BNR container, preserving the supplied CGFX.
Verify independently using the documented CBMD/LZ11/CWAV layout.
https://www.3dbrew.org/wiki/CBMD
https://www.3dbrew.org/wiki/BCWAV
"""
import argparse
import subprocess
from pathlib import Path
import struct
import wave

HERE = Path(__file__).resolve().parent

def decompress_lz11(b):
    assert b[0] == 0x11
    size = int.from_bytes(b[1:4],'little')
    assert 0 < size <= 0x80000
    out = bytearray()
    p = 4
    while len(out)<size:
        flags=b[p]; p+=1
        for i in range(7,-1,-1):
            if len(out)==size: break
            if not (flags & (1<<i)):
                out.append(b[p]);p+=1;continue
            a=b[p];p+=1
            hi=a>>4
            if hi==0:
                c=b[p];d=b[p+1];p+=2
                n=((a&15)<<4 | c>>4)+0x11
                dist=((c&15)<<8 | d)+1
            elif hi==1:
                c,d,e=b[p:p+3];p+=3
                n=((a&15)<<12 | c<<4 | d>>4)+0x111
                dist=((d&15)<<8 | e)+1
            else:
                n=hi+1
                dist=((a&15)<<8 | b[p])+1;p+=1
            assert dist<=len(out) and len(out)+n<=size
            for _ in range(n):out.append(out[-dist])
    return bytes(out),p

def verify(banner):
    assert banner[:4]==b'CBMD'
    model_at=struct.unpack_from('<I',banner,8)[0]
    snd_at=struct.unpack_from('<I',banner,0x84)[0]
    assert model_at==0x88 and model_at<snd_at and snd_at%16==0
    decoded,used=decompress_lz11(banner[model_at:snd_at])
    assert decoded==(HERE/'BPS_banner.cgfx').read_bytes()
    assert not any(banner[model_at+used:snd_at])
    assert decoded[:4]==b'CGFX' and b'CMDL' in decoded and b'CANM' in decoded
    # Reject the earlier invisible resource: a rig alone is not renderable.
    assert struct.unpack_from('<I',decoded,36)[0] > 0, 'No textures in DATA'
    cmdl=decoded.index(b'CMDL')-4
    mesh_count,_,material_count,_,shape_count=struct.unpack_from('<5I',decoded,cmdl+180)
    assert mesh_count>0 and material_count>0 and shape_count>0
    assert b'TXOB' in decoded and b'IMAG' in decoded
    sound=banner[snd_at:]
    assert sound[:4]==b'CWAV' and struct.unpack_from('<I',sound,12)[0]==len(sound)
    typ,_,info_at,info_size=struct.unpack_from('<HHII',sound,0x14)
    typ2,_,data_at,data_size=struct.unpack_from('<HHII',sound,0x20)
    assert (typ,typ2)==(0x7000,0x7001) and data_at==info_at+info_size
    assert sound[info_at:info_at+4]==b'INFO' and sound[data_at:data_at+4]==b'DATA'
    assert data_at+data_size==len(sound)
    codec,loop,_,rate,start,frames,_=struct.unpack_from('<BBHIIII',sound,info_at+8)
    assert codec==1 and loop==start==0 and 0<frames<=3*rate
    table=info_at+28
    assert struct.unpack_from('<I',sound,table)[0]==2
    channels=[]
    for i in range(2):
        kind,_,off=struct.unpack_from('<HHI',sound,table+4+8*i)
        assert kind==0x7100
        kind,_,off=struct.unpack_from('<HHI',sound,table+off)
        assert kind==0x1f00
        pos=data_at+8+off
        assert pos+frames*2<=len(sound)
        channels.append(sound[pos:pos+frames*2])
    with wave.open(str(HERE/'BPS_banner_audio.wav'),'rb') as src:
        assert (src.getframerate(),src.getnframes(),src.getnchannels(),src.getsampwidth())==(rate,frames,2,2)
        pcm=src.readframes(frames)
    assert channels[0]==b''.join(pcm[i:i+2] for i in range(0,len(pcm),4))
    assert channels[1]==b''.join(pcm[i+2:i+4] for i in range(0,len(pcm),4))
    print(f'BNR verified: CGFX {len(decoded)} bytes ({mesh_count} meshes, {material_count} materials, {shape_count} shapes; texture and animation present); {rate} Hz; {frames/rate:.2f}s; stereo; {len(banner)} bytes')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--verify-only',action='store_true')
    p.add_argument('--bannertool',default='bannertool')
    args=p.parse_args()
    output=HERE/'BPS_banner.bin'
    if not args.verify_only:
        temp=output.with_suffix('.tmp')
        subprocess.run([args.bannertool,'makebanner','-ci',str(HERE/'BPS_banner.cgfx'),'-a',str(HERE/'BPS_banner_audio.wav'),'-o',str(temp)],check=True)
        verify(temp.read_bytes())
        temp.replace(output)
    else:
        verify(output.read_bytes())
