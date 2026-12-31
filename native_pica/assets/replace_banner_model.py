"""Replace common CGFX in existing CBMD, preserving CWAV exactly."""
from collections import defaultdict,deque
from pathlib import Path
import struct
from build_banner import decompress_lz11,verify
H=Path(__file__).resolve().parent
def compress(data):
    out=bytearray(b'\x11'+len(data).to_bytes(3,'little'))
    table=defaultdict(lambda:deque(maxlen=32));p=0
    while p<len(data):
        flagpos=len(out);out.append(0)
        for bit in range(7,-1,-1):
            if p>=len(data):break
            best=0;dist=0
            for q in reversed(table.get(data[p:p+3],())):
                d=p-q
                if d>4096:break
                n=3;limit=min(0x10110,len(data)-p)
                while n<limit and data[p+n]==data[q+n]:n+=1
                if n>best:best=n;dist=d
                if n==limit:break
            if best>=3:
                out[flagpos]|=1<<bit;d=dist-1
                if best<=16:out.extend(((best-1)<<4|d>>8,d&255))
                elif best<=272:
                    n=best-17;out.extend((n>>4,(n&15)<<4|d>>8,d&255))
                else:
                    n=best-273;out.extend((0x10|n>>12,(n>>4)&255,(n&15)<<4|d>>8,d&255))
                count=best
            else:out.append(data[p]);count=1
            for i in range(p,p+count):
                if i+3<=len(data):table[data[i:i+3]].append(i)
            p+=count
    assert decompress_lz11(out)[0]==data
    return out
if __name__=='__main__':
    target=H/'BPS_banner.bin';old=target.read_bytes();at=struct.unpack_from('<I',old,8)[0];snd=struct.unpack_from('<I',old,0x84)[0]
    assert at==0x88 and not any(old[12:0x84]) and old[snd:snd+4]==b'CWAV'
    model=(H/'BPS_banner.cgfx').read_bytes();result=bytearray(old[:at])+compress(model)
    result+=bytes(-len(result)%16);struct.pack_into('<I',result,0x84,len(result));result+=old[snd:]
    verify(result);assert result[struct.unpack_from('<I',result,0x84)[0]:]==old[snd:]
    target.write_bytes(result)
