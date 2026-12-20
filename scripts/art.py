from PIL import Image, ImageDraw
from font import FONT_GLYPHS
import random, math

rng = random.Random(19)
colors = '090d24 141939 202651 303860 515c89 99abcf f5ffff ffdb54 59fada ff6893 48296a 71377c b54985 f57879 ffab71 fff1a1'.split()
for hue in 'ff3855 ff8522 ffe431 42ed75 229aff 7155ff e552fa'.split():
    rgb=bytes.fromhex(hue)
    for a,b in [(.36,0),(.68,0),(1,0),(.5,128)]:
        colors.append(bytes(min(255,int(c*a+b)) for c in rgb).hex())
def array(name,data,t='unsigned char'):
    print(f'static const {t} {name}[] __attribute__((aligned(4))) = {{'+','.join(map(str,data))+'};')
colors.append(colors[0])
array('palette',[sum((v>>3)<<(5*i) for i,v in enumerate(bytes.fromhex(c))) for c in colors],'unsigned short')
def glyph(c):
    return FONT_GLYPHS.get(c,FONT_GLYPHS[' '])[:7]
array('font',[int(''.join('0' if p=='.' else '1' for p in row),2) for i in range(32,127) for row in glyph(chr(i))])
im=Image.new('P',(240,160))
d=ImageDraw.Draw(im)
box=d.rectangle
for y,c in [(0,1),(18,2),(34,10),(48,11),(60,12),(68,13),(76,14),(88,0)]:
    box((0,y,239,159),c)
for _ in range(88):
    x,y=rng.randrange(240),rng.randrange(65)
    d.point((x,y),rng.choice([4,5,6]))
    if rng.randrange(9)==0:
        d.line((x-1,y,x+1,y),6);d.line((x,y-1,x,y+1),6)
d.ellipse((161,45,211,95),15)
for y in range(65,89,4): d.line((160,y,212,y),13,1+(y-65)//10)
for col in (10,1,0):
    x=0
    while x<240:
        w=rng.randrange(6,17);y=rng.randrange(59,83)+(10 if col==0 else 0)
        box((x,y,x+w,99),col)
        for i in range(x+2,x+w-1,4):
            for j in range(y+3,94,5):
                if rng.randrange(4)==0:box((i,j,i+1,j+1),rng.choice([12,4,8]))
        x+=w
for x in range(-600,901,64): d.line((120,89,x,160),2)
for y in (98,102,109,120,137,159):d.line((0,y,239,y),2)
# Hand-layered arcade lettering with stepped shadows.
for off,c in [(5,0),(3,10),(0,0),(0,None)]:
 for k,ch in enumerate('PIXELPANIC'):
    for j,row in enumerate(glyph(ch)):
        for i,p in enumerate(row):
            if p=='.':continue
            x=7+k*23+i*3;y=16+j*4+off+abs(5-k)
            r=2 if c!=None else 0
            box((x-r,y-r,x+2+r,y+3+r),c if c!=None else ([6,6,8,8,8,5,5] if k<5 else [15,15,7,7,14,13,9])[j])
# A rainbow worm weaving over the skyline.
for i in range(25):
    x=21+i*8;y=79+round(8*math.sin(i*.49));c=16+(i//3%7)*4
    for r,col in [(10,0),(8,c),(7,c+2)]:
        d.rounded_rectangle((x-r,y-r,x+r,y+r),radius=r//2,fill=col)
    box((x-5,y-5,x-2,y-4),c+3)
for x in [215,226]:
    d.rounded_rectangle((x-6,y-12,x+6,y+2),4,0)
    d.rounded_rectangle((x-4,y-10,x+4,y),3,6)
    box((x,y-7,x+3,y-2),0)
box((218,y+4,226,y+7),0);box((220,y+6,224,y+7),9)
array('title_art',im.tobytes())
# Mode 0 tiles. Index zero is transparent, 44 is opaque ink.
bg = bytearray(384 * 64)
obj = bytearray()
def put(index):
    bg[index*64:index*64+64]=im.tobytes()
for k in range(4):
    im=Image.new('P',(8,8),1)
    d=ImageDraw.Draw(im)
    d.line((0,0,7,0),2)
    d.line((0,0,0,7),2)
    d.point((0,0),3)
    if k==1:d.point((3,5),4)
    if k==2:d.point((6,2),3)
    if k==3:
        d.line((2,4,6,4),3)
        d.line((4,2,4,6),3)
        d.point((4,4),5)
    put(1+k)
for k in range(7):
    c=16+k*4
    im=Image.new('P',(8,8),c+1)
    d=ImageDraw.Draw(im)
    d.line((0,7,7,7),c)
    d.line((0,7,0,0,7,0),c+2)
    d.line((2,2,3,2),c+3)
    put(5+k)
    im=Image.new('P',(8,8),44)
    d=ImageDraw.Draw(im)
    d.rectangle((1,1,6,6),c+2)
    d.line((2,2,4,2),c+3)
    d.line((1,6,6,6),c+1)
    put(12+k)
    for direction in range(4):
        im=Image.new('P',(8,8),44)
        d=ImageDraw.Draw(im)
        for x in (0,7):
            for y in (0,7):d.point((x,y),0)
        d.rectangle((1,1,6,6),c+2)
        d.line((2,1,4,1),c+3)
        d.line((3,6,4,6),44)
        for x in (1,4):
            d.rectangle((x,2,x+2,4),6)
            d.point((x+1+(direction==0)-(direction==2),3+(direction==1)-(direction==3)),44)
        obj.extend(im.tobytes())
    put(20+k)
    for r in (0,1,2):
        im=Image.new('P',(8,8))
        d=ImageDraw.Draw(im)
        d.rectangle((r,r,7-r,7-r),44)
        d.rectangle((r+1,r+1,6-r,6-r),c+2)
        d.point((r+1,r+1),c+3)
        obj.extend(im.tobytes())
im=Image.new('P',(8,8),9)
ImageDraw.Draw(im).line((0,7,7,0),12,3)
put(19)
im=Image.new('P',(8,8))
d=ImageDraw.Draw(im)
for i in range(4):d.line((i,i+3,7-i,i+3),6)
obj.extend(im.tobytes())
for index in range(32,128):
    im=Image.new('P',(8,8),44)
    for y,row in enumerate(glyph(chr(index))):
        for x,p in enumerate(row):
            if p!='.':im.putpixel((x,y),6 if index<65 else 8)
    put(index)
for i in range(10):
    im=Image.frombytes('P',(8,8),bytes(bg[(48+i)*64:(49+i)*64]))
    put(128+i)
    bg[(128+i)*64:(129+i)*64]=im.tobytes().replace(bytes([6]),bytes([7]))
for index in range(32,91):
    tile=bg[index*64:(index+1)*64]
    for offset,color in [(128,9),(224,7)]:
        pos=(index+offset)*64
        bg[pos:pos+64]=bytes(color if pixel!=44 else 44 for pixel in tile)
for k in range(7):
    for amount in range(9):
        im=Image.new('P',(8,8),44)
        d=ImageDraw.Draw(im)
        d.rectangle((0,1,7,4),2)
        if amount:
            d.rectangle((0,1,amount-1,4),18+k*4)
            d.line((0,1,amount-1,1),19+k*4)
        put(320+k*9+amount)
array('arena_tiles',bg)
array('sprites',obj)
