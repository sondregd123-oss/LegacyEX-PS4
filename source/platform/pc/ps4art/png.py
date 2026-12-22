import struct,zlib
def read(path):
    d=open(path,'rb').read(); p=8; idat=b''; 
    while p<len(d):
        l,=struct.unpack_from('>I',d,p); t=d[p+4:p+8]; c=d[p+8:p+8+l]; p+=12+l
        if t==b'IHDR': w,h,bd,ct,_,_,il=struct.unpack('>IIBBBBB',c)
        elif t==b'IDAT': idat+=c
        elif t==b'PLTE': pal=c
    raw=zlib.decompress(idat); bpp={6:4,2:3,0:1,4:2}[ct]; stride=w*bpp
    rows=[];prev=bytearray(stride);i=0
    for y in range(h):
        f=raw[i];i+=1;line=bytearray(raw[i:i+stride]);i+=stride
        for x in range(stride):
            a=line[x-bpp] if x>=bpp else 0;b=prev[x];c=prev[x-bpp] if x>=bpp else 0
            if f==1:line[x]=(line[x]+a)&255
            elif f==2:line[x]=(line[x]+b)&255
            elif f==3:line[x]=(line[x]+(a+b)//2)&255
            elif f==4:
                pa=abs(b-c);pb=abs(a-c);pc=abs(a+b-2*c)
                line[x]=(line[x]+(a if pa<=pb and pa<=pc else b if pb<=pc else c))&255
        rows.append(bytes(line));prev=line
    return w,h,ct,bd,rows
def write(path,w,h,rows):
    raw=b''.join(b'\0'+r for r in rows)
    def ch(t,c): return struct.pack('>I',len(c))+t+c+struct.pack('>I',zlib.crc32(t+c)&0xffffffff)
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+ch(b'IDAT',zlib.compress(raw,9))+ch(b'IEND',b''))
