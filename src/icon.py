"""Build Windows icon resource using lossless PNG frames."""
import struct,zlib
from pathlib import Path
def chunk(t,b):
    return struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
def frame(n):
    rows=[]
    for j in range(n):
        scan=bytearray([0])
        for i in range(n):
            x,y=i*16//n,j*16//n
            hit=(abs(x-y)<=2 or abs(15-x-y)<=2) and 1<x<14 and 1<y<14
            color=(19,22,29,255) if min(x,15-x)+min(y,15-y)>1 else (0,0,0,0)
            if hit:
                color=([(120,130,140),(194,205,210),(238,241,245),(24,226,237),(0,186,255),(141,100,255),(252,69,202)][min(6,(x+int(y%3==0))//2)]+(255,))
            scan.extend(color)
        rows.append(bytes(scan))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',n,n,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows)))+chunk(b'IEND',b'')
sizes=(16,32,48,64,128,256)
idx=struct.pack('<HHH',0,1,len(sizes))
out=b''
for n in sizes:
    img=frame(n)
    idx+=struct.pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(img),6+len(sizes)*16+len(out))
    out+=img
Path(__file__).with_name('ax.ico').write_bytes(idx+out)
