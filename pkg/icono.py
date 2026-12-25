from PIL import Image, ImageDraw, ImageFont
import math,random
random.seed(5); W=512; im=Image.new('RGB',(W,W)); d=ImageDraw.Draw(im)
for y in range(W):
    t=y/W; d.line([(0,y),(W,y)],fill=(int(30+150*t),int(18+70*t),int(28+10*t)))
for r,c in((92,(250,190,110)),(84,(255,215,150))): d.ellipse([256-r,215-r,256+r,215+r],fill=c)
for k,(b,c) in enumerate([(300,(70,34,34)),(350,(48,24,28)),(405,(24,13,18))]):
    p=[(0,W)]
    for x in range(0,W+8,8): p.append((x,b+28*math.sin(x/70+k*2)+14*math.sin(x/23+k)))
    d.polygon(p+[(W,W)],fill=c)
f=lambda s:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf',s)
for t,s,y in(('OpenMW',84,408),('PS4 - prueba 2',30,472)):
    w=d.textlength(t,font=f(s)); d.text(((W-w)/2,y-s*.55),t,font=f(s),fill=(255,226,180),stroke_width=3,stroke_fill=(20,8,10))
im.save('sce_sys/icon0.png')
