# Ciudad pesada de prueba: miles de piezas con texturas distintas, para medir rendimiento. Autor: MXV9
src=open('/home/claude/mw/host/mini.py').read()
src=src.replace("D='/home/claude/mw/host/juego/data/'","D='/tmp/ps4/ciudad/Morrowind/Data Files/'")
cab,resto=src.split("# ---- esm\n")
exec(cab)
def multi(p,partes):
    n=Nif(); k=len(partes); n.b.append(b''); ch=[]
    for i,(V,N,UV,T,tex) in enumerate(partes):
        a=len(n.b); ch.append(a)
        n.add('NiTriShape',av(f'Tri {i}',[a+2,a+4])+S.pack('<ii',a+1,-1))
        c=np.mean(V,0); R=max(np.linalg.norm(np.array(v)-c) for v in V)
        d=S.pack('<HI',len(V),1)+b''.join(S.pack('<3f',*v) for v in V)+S.pack('<I',1)+b''.join(S.pack('<3f',*v) for v in N)+S.pack('<4f',*c,R)+S.pack('<I',0)
        d+=S.pack('<HI',1,1)+b''.join(S.pack('<2f',*v) for v in UV)+S.pack('<HI',len(T),len(T)*3)+b''.join(S.pack('<3H',*t) for t in T)+S.pack('<H',0)
        n.add('NiTriShapeData',d)
        n.add('NiTexturingProperty',net('')+S.pack('<HII',1,2,7)+S.pack('<IiIIIhhH',1,a+3,3,2,0,0,-75,0)+S.pack('<6I',*[0]*6))
        n.add('NiSourceTexture',net('')+S.pack('<B',1)+st(tex)+S.pack('<IIIB',5,2,3,1))
        n.add('NiMaterialProperty',net(f'm{i%5}')+S.pack('<H14f',1,1,1,1,1,1,1,0,0,0,0,0,0,10,1))
    L=n.b[1:]; 
    t='NiNode'; n.b[0]=S.pack('<I',len(t))+t.encode()+av('raiz',[])+S.pack('<I',k)+b''.join(S.pack('<i',c) for c in ch)+S.pack('<I',0)
    n.save(p,0)
def cajas(cx,cy,cz,w,d,h,sub=4):
    V=[];N=[];UV=[];T=[]
    for ax,sg in[(0,1),(0,-1),(1,1),(1,-1),(2,1),(2,-1)]:
        nn=[0,0,0];nn[ax]=sg; a,b=[i for i in range(3) if i!=ax]; k=len(V)
        for i in range(sub+1):
            for j in range(sub+1):
                v=[0,0,0];v[ax]=sg;v[a]=2*i/sub-1;v[b]=2*j/sub-1; V.append((cx+v[0]*w,cy+v[1]*d,cz+(v[2]+1)*h)); N.append(nn); UV.append((i/sub*2,j/sub*2))
        for i in range(sub):
            for j in range(sub):
                q=[k+i*(sub+1)+j,k+(i+1)*(sub+1)+j,k+(i+1)*(sub+1)+j+1,k+i*(sub+1)+j+1]; t=[(q[0],q[1],q[2]),(q[0],q[2],q[3])]
                A,B,C=[np.array(V[x]) for x in t[0]]; fl=np.dot(np.cross(B-A,C-A),nn)<0
                T+=[x[::-1] if fl else x for x in t]
    return V,N,UV,T
NT=48
for i in range(NT): dds(f'c{i:02}.dds',noise(256,tuple(60+rng.random(3)*140),70))
NM=60
for m in range(NM):
    P=[]; k=int(rng.integers(3,7)); s=60+rng.random()*160
    for q in range(k): P.append((*cajas(*( (rng.random(2)-.5)*s*1.5),rng.random()*s*.5,s*(.3+rng.random()*.5),s*(.3+rng.random()*.5),s*(.3+rng.random()*.6),4),f'c{int(rng.integers(NT)):02}.dds'))
    multi(f'e{m:02}.nif',P)
resto=resto.replace("for m in 'casa pilar planta vidrio color piso'.split():","for m in 'casa pilar planta vidrio color piso'.split()+[f'e{i:02}' for i in range(NM)]:")
import os as _o; NREF=int(_o.environ.get('NREF','250'))
resto=resto.replace("for k in range(60):","for k in range(NREF):").replace("m=['casa','pilar','planta','color','farol','vidrio','pilar','planta'][k%8] ;","m=(f'e{int(rng.integers(NM)):02}' if k%16 else 'farol') if k%5 else 'planta';")
resto=resto.replace("open(D+'mini.omwgame','wb')","open(D+'Morrowind.esm','wb')")
exec(resto)
