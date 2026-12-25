# Juego minimo propio (nada de Bethesda) para probar el motor: terreno, estaticos NIF, texturas DXT, luces, agua, cielo.
import struct as S, math, os, numpy as np
D='/home/claude/mw/host/juego/data/'; os.makedirs(D+'meshes',exist_ok=True); os.makedirs(D+'textures/water',exist_ok=True)
z=lambda s:s.encode()+b'\0'
def sub(n,d): return n.encode()+S.pack('<I',len(d))+d
def rec(n,*s): b=b''.join(s); return n.encode()+S.pack('<III',len(b),0,0)+b
# ---- texturas DXT1/DXT5
def dds(name,im,alpha=False):
    h,w=im.shape[:2]; mips=[]; cur=im.astype(np.float32)
    while True:
        mips.append(cur.copy()); 
        if cur.shape[0]<=1 and cur.shape[1]<=1: break
        if min(cur.shape[:2])<=4: break
        cur=(cur[::2,::2]+cur[1::2,::2]+cur[::2,1::2]+cur[1::2,1::2])/4
    out=b''
    for m in mips:
        H,W=m.shape[:2]
        for y in range(0,H,4):
            for x in range(0,W,4):
                b=m[y:y+4,x:x+4].reshape(-1,m.shape[2]); l=b[:,:3].sum(1); hi=b[l.argmax(),:3]; lo=b[l.argmin(),:3]
                q=lambda c:(int(c[0])>>3)<<11|(int(c[1])>>2)<<5|int(c[2])>>3
                a,c=q(hi),q(lo); 
                if a<c: a,c=c,a; hi,lo=lo,hi
                bits=0
                if a!=c:
                    t=((b[:,:3]-lo)@(hi-lo))/max(1e-3,((hi-lo)**2).sum()); 
                    for i,v in enumerate(t): bits|=(1 if v<1/6 else 3 if v<.5 else 2 if v<5/6 else 0)<<(2*i)
                if alpha:
                    ab=0
                    for i,v in enumerate(b[:,3]): ab|=(0 if v>127 else 1)<<(3*i)
                    out+=bytes([255,0])+ab.to_bytes(6,'little')
                out+=S.pack('<HHI',a,c,bits)
    hd=b'DDS '+S.pack('<IIIIIII44x',124,0x0A1007,h,w,w*h//(1 if alpha else 2),0,len(mips))+S.pack('<II4sIIIII',32,4,b'DXT5' if alpha else b'DXT1',0,0,0,0,0)+S.pack('<IIIII',0x401008,0,0,0,0)
    open(D+'textures/'+name,'wb').write(hd+out)
rng=np.random.default_rng(3)
def noise(n,base,amp):
    a=np.zeros((n,n))
    for k in(4,8,16,32,64): a+=np.kron(rng.random((k,k)),np.ones((n//k,n//k)))/k**.4
    a=(a-a.min())/(a.max()-a.min()); return np.clip(np.array(base)+(a[...,None]-.5)*amp,0,255)
dds('pasto.dds',noise(128,(70,110,45),70)); dds('tierra.dds',noise(128,(120,90,55),60)); dds('piedra.dds',noise(128,(130,128,120),90)); dds('_land_default.dds',noise(128,(110,80,50),60))
lad=noise(128,(150,70,50),40); lad[::16]=200; lad[:,::32]=200; dds('ladrillo.dds',lad)
r=noise(128,(40,120,40),60); yy,xx=np.mgrid[0:128,0:128]; al=(np.sin(xx*.5)+np.sin(yy*.5)>-.2)*255.; dds('hoja.dds',np.dstack([r,al]),True)
# ---- NIF 4.0.0.2
class Nif:
    def __init__(s): s.b=[]
    def add(s,t,d): s.b.append(S.pack('<I',len(t))+t.encode()+d); return len(s.b)-1
    def save(s,p,root): open(D+'meshes/'+p,'wb').write(b'NetImmerse File Format, Version 4.0.0.2\n'+S.pack('<II',0x04000002,len(s.b))+b''.join(s.b)+S.pack('<Ii',1,root))
st=lambda t:S.pack('<I',len(t))+t.encode()
net=lambda n:st(n)+S.pack('<ii',-1,-1)
av=lambda n,props,t=(0,0,0):net(n)+S.pack('<H3f9ff3f',4,*t,1,0,0,0,1,0,0,0,1,1,0,0,0)+S.pack('<I',len(props))+b''.join(S.pack('<i',p) for p in props)+S.pack('<I',0)
def malla(p,V,N,UV,T,tex,alpha=False,glow=0,colors=None):
    n=Nif(); # 0 nodo,1 shape,2 data,3 tex,4 src,5 mat,6 alpha
    props=[3,5]+([6] if alpha else [])
    n.add('NiNode',av('raiz',[])+S.pack('<Ii',1,1)+S.pack('<I',0))
    n.add('NiTriShape',av('Tri '+p,props)+S.pack('<ii',2,-1))
    c=np.mean(V,0); R=max(np.linalg.norm(np.array(v)-c) for v in V)
    d=S.pack('<HI',len(V),1)+b''.join(S.pack('<3f',*v) for v in V)+S.pack('<I',1)+b''.join(S.pack('<3f',*v) for v in N)+S.pack('<4f',*c,R)
    d+=S.pack('<I',1 if colors else 0)+(b''.join(S.pack('<4f',*v) for v in colors) if colors else b'')
    d+=S.pack('<HI',1,1)+b''.join(S.pack('<2f',*v) for v in UV)+S.pack('<HI',len(T),len(T)*3)+b''.join(S.pack('<3H',*t) for t in T)+S.pack('<H',0)
    n.add('NiTriShapeData',d)
    n.add('NiTexturingProperty',net('')+S.pack('<HII',1,2,7)+S.pack('<IiIIIhhH',1,4,3,2,0,0,-75,0)+S.pack('<6I',*[0]*6))
    n.add('NiSourceTexture',net('')+S.pack('<B',1)+st(tex)+S.pack('<IIIB',5,2,3,1))
    n.add('NiMaterialProperty',net('m')+S.pack('<H14f',1,1,1,1,1,1,1,0,0,0,glow,glow,glow,10,1))
    if alpha: n.add('NiAlphaProperty',net('')+S.pack('<HB',0x12EC|1 if alpha=='mezcla' else 0x12EC,100))
    n.save(p,0)
def caja(w,d,h,u=1):
    V=[];N=[];UV=[];T=[]
    for ax,sg in[(0,1),(0,-1),(1,1),(1,-1),(2,1),(2,-1)]:
        n=[0,0,0];n[ax]=sg; a,b=[i for i in range(3) if i!=ax]; k=len(V)
        for s,t in[(-1,-1),(1,-1),(1,1),(-1,1)]:
            v=[0,0,0];v[ax]=sg;v[a]=s;v[b]=t; V.append((v[0]*w,v[1]*d,(v[2]+1)*h)); N.append(n); UV.append(((s+1)/2*u,(t+1)/2*u))
        q=[(0,1,2),(0,2,3)]; A,B,C=[np.array(V[k+i]) for i in q[0]]; fl=np.dot(np.cross(B-A,C-A),n)<0
        T+=[tuple(k+i for i in(t[::-1] if fl else t)) for t in q]
    return V,N,UV,T
malla('casa.nif',*caja(200,160,120,3),'ladrillo.dds'); malla('pilar.nif',*caja(24,24,140,1),'piedra.dds'); malla('planta.nif',*caja(50,50,50,1),'hoja.dds','corte'); malla('vidrio.nif',*caja(40,40,60,1),'hoja.dds','mezcla'); malla('farol.nif',*caja(10,10,14,1),'piedra.dds',glow=1.)
malla('piso.nif',*caja(1200,1200,8,8),'piedra.dds')
VC=[(1,.3,.3,1),(.3,1,.3,1),(.3,.3,1,1),(1,1,1,1)]*6; malla('color.nif',*caja(40,40,40,1),'piedra.dds',colors=VC)
def esqueleto(p):
    n=Nif(); L=['Bip01','Bip01 Pelvis','Bip01 Spine','Bip01 Spine1','Bip01 Spine2','Bip01 Neck','Bip01 Head','Bip01 L Clavicle','Bip01 R Clavicle','Weapon Bone','Shield Bone','Camera','Bounding Box']
    n.add('NiNode',av('raiz',[])+S.pack('<Ii',1,1)+S.pack('<I',0))
    for i,b in enumerate(L):
        h=(0,0,66 if i<=1 else 9 if i<6 else 6); 
        n.add('NiNode',av(b,[],h)+(S.pack('<Ii',1,i+2) if i+1<len(L) else S.pack('<I',0))+S.pack('<I',0))
    n.save(p,0)
for b in 'base_anim xbase_anim xbase_anim_female xbase_anim.1st base_anim.1st base_animkna xargonian_swimkna'.split(): esqueleto(b+'.nif')
def domo(p,R0,tex,col=None,zc=-300):
    V=[];N=[];UV=[];T=[];C=[]
    for j in range(9):
        for i in range(33):
            a=i/32*2*math.pi; e=j/8*math.pi/2; v=(R0*math.cos(e)*math.cos(a),R0*math.cos(e)*math.sin(a),R0*math.sin(e)*.6+zc); V.append(v);N.append((0,0,-1));UV.append((math.cos(e)*math.cos(a)*2,math.cos(e)*math.sin(a)*2)); C.append((1,1,1,1 if not col else min(1,j/3)))
    for j in range(8):
        for i in range(32):
            k=j*33+i; T+=[(k,k+33,k+1),(k+1,k+33,k+34)]
    malla(p,V,N,UV,T,tex,'mezcla',colors=C)
domo('sky_atmosphere.nif',6000,'piedra.dds'); domo('sky_clouds_01.nif',5000,'tx_sky_clear.dds',1); domo('sky_night_01.nif',5500,'tx_sky_clear.dds',1)
nb=noise(128,(200,205,215),60); dds('tx_sky_clear.dds',np.dstack([nb,np.clip((nb[...,0]-150)*3,0,255)]),True); dds('tx_sky_cloudy.dds',np.dstack([nb,np.clip((nb[...,0]-120)*3,0,255)]),True)
for k,cc in(('tx_sun_05',(255,240,200)),('tx_sun_flash_grey_05',(255,255,255)),('tx_masser_full',(200,120,90)),('tx_secunda_full',(210,210,220))):
    rr=np.hypot(xx-64,yy-64); dds(k+'.dds',np.dstack([np.full((128,128,3),cc,float),np.clip((60-rr)*20,0,255)]),True)
for i in range(32): dds(f'water/water{i:02}.dds',np.roll(noise(64,(50,90,130),50),i*2,0)[:64,:64])
# ---- esm
R=[]
sk='Block Armorer MediumArmor HeavyArmor'.split()
import re
_g=open('/home/claude/mw/src/openmw/apps/opencs/model/world/defaultgmsts.cpp').read()
def arr(n): return re.sub(r'//.*','',re.search(r'::'+n+r'\[[^\]]*\]\s*=\s*\{(.*?)\};',_g,re.S).group(1))
nm=lambda n:re.findall(r'"(\w+)"',arr(n)); val=lambda n:[float(x.strip().rstrip('fF')) for x in arr(n).split(',') if x.strip()]
for n,v in zip(nm('Floats'),val('FloatsDefaultValues')): R.append(rec('GMST',sub('NAME',n.encode()),sub('FLTV',S.pack('<f',v))))
for n,v in zip(nm('Ints'),val('IntsDefaultValues')): R.append(rec('GMST',sub('NAME',n.encode()),sub('INTV',S.pack('<i',int(v)))))
for n in nm('Strings'): R.append(rec('GMST',sub('NAME',n.encode()),sub('STRV',n[1:].encode())))
for g,v in dict(gamehour=10,day=16,month=7,year=427,dayspassed=1,timescale=30,pcrace=0,pcvampire=0,pcwerewolf=0,pcknownwerewolf=0,chargenstate=-1,crimegoldturnin=0,crimegolddiscount=0,npcvoicedistance=750,random100=0,pchascrimegold=0,pchasgolddiscount=0,pchasturnin=0,vampclan=0).items(): R.append(rec('GLOB',sub('NAME',z(g)),sub('FNAM',b'f'),sub('FLTV',S.pack('<f',v))))
for i in range(143): R.append(rec('MGEF',sub('INDX',S.pack('<i',i)),sub('MEDT',S.pack('<ifiiiifff',0,1,0,255,255,255,1,1,1))))
for i in range(27): R.append(rec('SKIL',sub('INDX',S.pack('<i',i)),sub('SKDT',S.pack('<ii4f',i%8,i%3,1,1,1,1)),sub('DESC',b'x')))
R.append(rec('CLAS',sub('NAME',z('acrobat')),sub('FNAM',z('Prueba')),sub('CLDT',S.pack('<15i',0,1,0,*range(10),1,0))))
R.append(rec('RACE',sub('NAME',z('dark elf')),sub('FNAM',z('Prueba')),sub('RADT',S.pack('<14i16i4fi',*([-1,0]*7),*([40]*16),1,1,1,1,1))))
R.append(rec('NPC_',sub('NAME',z('player')),sub('FNAM',z('Jugador')),sub('RNAM',z('dark elf')),sub('CNAM',z('acrobat')),sub('ANAM',z('')),sub('BNAM',z('')),sub('KNAM',z('')),sub('NPDT',S.pack('<h8B27BxHHHBBBxi',1,*[50]*8,*[30]*27,100,100,100,50,0,0,0)),sub('FLAG',S.pack('<i',0x18))))
for i,t in enumerate(['pasto','tierra','piedra']): R.append(rec('LTEX',sub('NAME',z(t)),sub('INTV',S.pack('<i',i)),sub('DATA',z(t+'.tga'))))
for m in 'casa pilar planta vidrio color piso'.split(): R.append(rec('STAT',sub('NAME',z(m)),sub('MODL',z(m+'.nif'))))
R.append(rec('LIGH',sub('NAME',z('farol')),sub('MODL',z('farol.nif')),sub('LHDT',S.pack('<fiiiII',1,1,-1,600,0x0040A0FF,0))))
H=lambda x,y:(math.sin(x/900)*math.cos(y/1100)*260+math.sin(x/333+y/517)*60+180)
def land(cx,cy):
    h=[[round(H(cx*8192+i*128,cy*8192+j*128)/8) for i in range(65)] for j in range(65)]
    base=h[0][0]; v=bytearray(); prow=0
    for j in range(65):
        if j==0: v.append(0)
        else: v+=S.pack('b',max(-127,min(127,h[j][0]-h[j-1][0])))
        for i in range(1,65): v+=S.pack('b',max(-127,min(127,h[j][i]-h[j][i-1])))
    n=bytearray(); c=bytearray()
    for j in range(65):
        for i in range(65):
            x,y=cx*8192+i*128,cy*8192+j*128; q=np.array([H(x-64,y)-H(x+64,y),H(x,y-64)-H(x,y+64),128.]); q/=np.linalg.norm(q); n+=S.pack('3b',*[int(k*127) for k in q]); c+=bytes([255,255-(i%8==0)*40,255])
    tx=b''.join(S.pack('<H',1+((i//4+j//4+cx+cy)%3)) for j in range(16) for i in range(16))
    return rec('LAND',sub('INTV',S.pack('<ii',cx,cy)),sub('DATA',S.pack('<I',7)),sub('VNML',bytes(n)),sub('VHGT',S.pack('<f',base)+bytes(v)+b'\0\0\0'),sub('WNAM',bytes(81)),sub('VCLR',bytes(c)),sub('VTEX',tx))
fr=0
for cx in range(-2,3):
    for cy in range(-2,3):
        refs=b''
        for k in range(60):
            m=['casa','pilar','planta','color','farol','vidrio','pilar','planta'][k%8] ; x=cx*8192+rng.random()*8192; y=cy*8192+rng.random()*8192
            if abs(x-1000)<500 and abs(y-1000)<500: continue
            fr+=1; refs+=sub('FRMR',S.pack('<I',fr))+sub('NAME',z(m))+sub('DATA',S.pack('<6f',x,y,H(x,y)-10+(80 if m=='farol' else 0),0,0,rng.random()*6))
        R.append(rec('CELL',sub('NAME',z('Prado' if cx==cy==0 else '')),sub('DATA',S.pack('<Iii',2,cx,cy)),refs)); R.append(land(cx,cy))
refs=b''
for m,x,y in[('piso',0,0),('casa',0,900),('casa',600,0),('pilar',-200,300),('farol',0,200),('color',150,400),('planta',-300,500)]: fr+=1; refs+=sub('FRMR',S.pack('<I',fr))+sub('NAME',z(m))+sub('DATA',S.pack('<6f',x,y,-60 if m=='piso' else -44,0,0,0))
R.append(rec('CELL',sub('NAME',z('Cuarto')),sub('DATA',S.pack('<Iii',1,0,0)),sub('AMBI',S.pack('<IIIf',0x404040,0x808080,0x202020,.1)),refs))
hd=rec('TES3',sub('HEDR',S.pack('<fI32s256sI',1.3,1,b'MXV9',b'Prueba del motor',len(R))))
open(D+'mini.omwgame','wb').write(hd+b''.join(R)); print(len(R),fr)
