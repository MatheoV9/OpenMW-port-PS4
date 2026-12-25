# Mundo con muchas combinaciones de material juntas: sirve para que la consola encuentre los shaders ya compilados. Autor: MXV9
import os
os.makedirs('/tmp/ps4m/juego/Data Files/textures',exist_ok=True)
src=open('/home/claude/mw/host/mini.py').read().replace("D='/home/claude/mw/host/juego/data/'","D='/tmp/ps4m/juego/Data Files/'")
cab,resto=src.split("# ---- esm\n"); exec(cab)
def pieza(n,x,y,z0,texs,col,alf,vm):
    V,N,UV,T=caja(18,18,18); V=[(a+x,b+y,c+z0) for a,b,c in V]; a=len(n.b); props=[]
    n.b+=[b'']*2; 
    c=np.mean(V,0); R=max(np.linalg.norm(np.array(v)-c) for v in V)
    d=S.pack('<HI',len(V),1)+b''.join(S.pack('<3f',*v) for v in V)+S.pack('<I',1)+b''.join(S.pack('<3f',*v) for v in N)+S.pack('<4f',*c,R)
    d+=S.pack('<I',1 if col else 0)+(b''.join(S.pack('<4f',*v) for v in VC) if col else b'')
    d+=S.pack('<HI',1,1)+b''.join(S.pack('<2f',*v) for v in UV)+S.pack('<HI',len(T),len(T)*3)+b''.join(S.pack('<3H',*t) for t in T)+S.pack('<H',0)
    t='NiTriShapeData'; n.b[a+1]=S.pack('<I',len(t))+t.encode()+d
    fu={}
    for s,tx in texs.items(): fu[s]=n.add('NiSourceTexture',net('')+S.pack('<B',1)+st(tx)+S.pack('<IIIB',5,2,3,1))
    b=net('')+S.pack('<HII',1,2,7)
    for s in range(7): b+=S.pack('<IiIIIhhH',1,fu[s],3,2,0,0,-75,0) if s in fu else S.pack('<I',0)
    props.append(n.add('NiTexturingProperty',b))
    props.append(n.add('NiMaterialProperty',net('m')+S.pack('<H14f',1,1,1,1,1,1,1,0,0,0,0,0,0,10,1)))
    if alf is not None: props.append(n.add('NiAlphaProperty',net('')+S.pack('<HB',alf,100)))
    if col and vm: props.append(n.add('NiVertexColorProperty',net('')+S.pack('<HII',0,*vm)))
    t='NiTriShape'; n.b[a]=S.pack('<I',len(t))+t.encode()+av(f'Tri {a}',props)+S.pack('<ii',a+1,-1); return a
TX=[{0:'piedra.dds'},{0:'ladrillo.dds',4:'pasto.dds'},{0:'piedra.dds',1:'tierra.dds'},{0:'tierra.dds',2:'piedra.dds'},{0:'ladrillo.dds',6:'hoja.dds'},{0:'piedra.dds',2:'tierra.dds',4:'pasto.dds'}]
AL=[None,0x12EC,0x12ED,0x10ED,0x100D]   # nada, corte, mezcla con corte, mezcla, suma
CO=[(0,None),(1,None),(1,(1,0)),(1,(0,1))]
nom=[]
for i,tx in enumerate(TX):
    n=Nif(); n.b.append(b''); ch=[]
    for j,al in enumerate(AL):
        for k,(co,vm) in enumerate(CO):
            tt={s:('hoja.dds' if s==0 and al is not None else t) for s,t in tx.items()}
            ch.append(pieza(n,(k-1.5)*50,0,j*45,tt,co,al,vm))
    t='NiNode'; n.b[0]=S.pack('<I',len(t))+t.encode()+av('raiz',[])+S.pack('<I',len(ch))+b''.join(S.pack('<i',c) for c in ch)+S.pack('<I',0)
    n.save(f'mu{i}.nif',0); nom.append(f'mu{i}')
resto=resto.replace("for m in 'casa pilar planta vidrio color piso'.split():","for m in nom: R.append(rec('ACTI',sub('NAME',z('a'+m)),sub('MODL',z(m+'.nif')),sub('FNAM',z('Muestra'))))\nfor m in 'casa pilar planta vidrio color piso'.split()+nom:")
resto=resto.replace("        R.append(rec('CELL',sub('NAME',z('Prado'","""        if cx==cy==0:
            for q in range(12):
                m=('a' if q%2 else '')+nom[q//2]; x=4096+(q//2-2.5)*215; y=4096+1150; fr+=1; refs+=sub('FRMR',S.pack('<I',fr))+sub('NAME',z(m))+sub('DATA',S.pack('<6f',x,y,H(4096,4096)+(330 if q%2 else 60),0,0,0))
        R.append(rec('CELL',sub('NAME',z('Prado'""",1)
resto=resto.replace("open(D+'mini.omwgame','wb')","open(D+'Morrowind.esm','wb')")
exec(resto)
