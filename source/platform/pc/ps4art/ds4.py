import sys,math
sys.path.insert(0,'.')
import png
W,H=68,47
OUT=(0x52,0x52,0x52,255); BODY=(0xfb,0xfb,0xfb,255); SH1=(0xe1,0xdd,0xdc,255)
SH2=(0xcf,0xc9,0xc4,255); SH3=(0xb3,0xab,0xa4,255); DARK=(0x63,0x63,0x63,255); CLR=(0,0,0,0)
def body(x,y):
    # main slab
    if 6<=x<=61 and 6<=y<=29:
        cx=min(max(x,12),55); cy=min(max(y,12),29)
        if (x-cx)**2+(y-cy)**2<=36: return True
    # grips
    for gx in (14,53):
        if ((x-gx)/9.5)**2+((y-31)/13.0)**2<=1 and y<=43: return True
    # middle bottom between sticks, gently curved
    if 18<=x<=49 and 20<=y<=31-abs(x-33.5)//8: return True
    # shoulders
    if (9<=x<=21 or 46<=x<=58) and 3<=y<=7: return True
    return False
g=[[CLR]*W for _ in range(H)]
m=[[body(x,y) for x in range(W)] for y in range(H)]
for y in range(H):
    for x in range(W):
        if not m[y][x]: continue
        edge=any(not(0<=x+dx<W and 0<=y+dy<H and m[y+dy][x+dx]) for dx,dy in((1,0),(-1,0),(0,1),(0,-1)))
        if edge: g[y][x]=OUT; continue
        below=sum(1 for k in (1,2) if not(y+k<H and m[y+k][x]))
        g[y][x]=SH2 if below==1 else SH1 if below==2 else BODY
        if 3<=y<=7 and (9<=x<=21 or 46<=x<=58): g[y][x]=SH1
def put(x,y,c):
    if 0<=x<W and 0<=y<H: g[y][x]=c
def rect(x0,y0,x1,y1,fill,line=OUT):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            put(x,y,line if x in(x0,x1) or y in(y0,y1) else fill)
def circle(cx,cy,r,fill,line=OUT,inner=None):
    for y in range(cy-r-1,cy+r+2):
        for x in range(cx-r-1,cx+r+2):
            d=math.hypot(x-cx,y-cy)
            if d<=r+0.4: put(x,y,line if d>r-0.6 else fill)
    if inner: 
        for y in range(cy-1,cy+2):
            for x in range(cx-1,cx+2): put(x,y,inner)
# shoulder line
for x in range(9,22): put(x,7,OUT)
for x in range(46,59): put(x,7,OUT)
# touchpad
rect(24,7,43,17,SH1)
for x in range(25,43): put(x,16,SH2)
# share / options
rect(20,8,21,11,DARK,OUT); rect(46,8,47,11,DARK,OUT)
# d-pad
for (x0,y0,x1,y1) in ((13,10,17,20),(10,13,20,17)): rect(x0,y0,x1,y1,BODY)
for x in range(14,17):
    for y in range(11,20): put(x,y,BODY)
for x in range(11,20):
    for y in range(14,17): put(x,y,BODY)
put(15,15,SH2)
# face buttons
for (cx,cy) in ((53,11),(49,15),(57,15),(53,19)): circle(cx,cy,2,BODY)
# sticks
for cx in (24,43):
    circle(cx,25,4,SH1); circle(cx,25,2,SH3,OUT)
# home button
circle(33,22,1,SH2)
def render(scale,cw,ch,ox,oy,path):
    rows=[]
    for py in range(ch):
        r=bytearray()
        for px in range(cw):
            gx=(px-ox)//scale; gy=(py-oy)//scale
            c=g[gy][gx] if 0<=gx<W and 0<=gy<H and px>=ox and py>=oy else CLR
            r+=bytes(c)
        rows.append(bytes(r))
    png.write(path,cw,ch,rows)
render(6,410,283,1,0,sys.argv[1]); render(3,209,142,1,0,sys.argv[2])
