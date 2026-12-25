# Atlas de texto: DejaVu Sans y DejaVu Serif Bold (licencia libre)
from PIL import Image, ImageDraw, ImageFont
D='/usr/share/fonts/truetype/dejavu/'; W=1024; im=Image.new('L',(W,W)); d=ImageDraw.Draw(im); d.rectangle((0,0,7,7),fill=255)
C=[*range(33,127),*range(161,256),0x2715,0x25CB,0x25A1,0x25B3,0x25B2,0x25BC,0x25C0,0x25B6,0x2713,0x2026,0x2013,0x2022]
x,y,rh=10,0,0; out=[]
for name,file,size,chars in(('texto','DejaVuSans.ttf',32,C),('titulo','DejaVuSerif-Bold.ttf',46,[*range(33,127),*range(192,256),161,191])):
    f=ImageFont.truetype(D+file,size); asc,desc=f.getmetrics(); g=[]
    for c in chars:
        ch=chr(c); l,t,r,b=d.textbbox((0,0),ch,font=f); w,h=r-l+2,b-t+2
        if x+w>=W: x=0; y+=rh+1; rh=0
        assert y+h<W,'no entra'
        d.text((x-l+1,y-t+1),ch,font=f,fill=255); g.append((c,x,y,w,h,l-1,t-1,round(f.getlength(ch)*64))); x+=w+1; rh=max(rh,h)
    out.append(f'static const Letra k_{name}[] = {{'+','.join('{%d,%d,%d,%d,%d,%d,%d,%d}'%q for q in g)+'};\n'+f'static const Fuente F_{name} = {{ k_{name}, {len(g)}, {asc+desc}, {round(f.getlength(" ")*64)} }};\n')
open('fuente.bin','wb').write(im.tobytes()); im.save('/tmp/atlas.png')
open('/home/claude/mw/src/openmw/apps/openmw/fuente.inc','w').write('// Generado por fuente.py. DejaVu Sans / DejaVu Serif Bold.\n'+''.join(out)); print(y+rh,len(C))
