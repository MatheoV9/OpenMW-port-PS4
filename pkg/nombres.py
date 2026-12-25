# Cambia en la tabla de importes zlAlgo por glAlgo (ver SDL_ps4gl.c). Autor: MXV9
import struct,sys
p=sys.argv[1]; b=bytearray(open(p,'rb').read())
ph,=struct.unpack_from('<Q',b,32); n,=struct.unpack_from('<H',b,56); S=[struct.unpack_from('<IIQQQQQQ',b,ph+56*i) for i in range(n)]
off=lambda v: next(s[2]+v-s[3] for s in S if s[0]==1 and s[3]<=v<s[3]+s[5])
d=next(s for s in S if s[0]==2); D={}
for i in range(d[2],d[2]+d[5],16):
    t,v=struct.unpack_from('<QQ',b,i); D.setdefault(t,v)
st,sy=off(D[5]),off(D[6]); hechos=set()
for k in range((D[5]-D[6])//24 if D[5]>D[6] else 0): pass
nsym,=struct.unpack_from('<I',b,off(D[4])+4)
for k in range(nsym):
    o,=struct.unpack_from('<I',b,sy+24*k)
    if b[st+o:st+o+2]==b'zl' and struct.unpack_from('<H',b,sy+24*k+6)[0]==0: b[st+o]=ord('g'); hechos.add(o)
# create-fself busca los nombres en .symtab: ahi tambien
sh,=struct.unpack_from('<Q',b,40); es,ns=struct.unpack_from('<HH',b,58)
H=[struct.unpack_from('<IIQQQQIIQQ',b,sh+es*i) for i in range(ns)]
for h in H:
    if h[1]!=2: continue
    t=H[h[6]][4]
    for k in range(h[5]//24):
        o,=struct.unpack_from('<I',b,h[4]+24*k)
        if b[t+o:t+o+2]==b'zl' and struct.unpack_from('<H',b,h[4]+24*k+6)[0]==0: b[t+o]=ord('g')
print('funciones graficas conectadas:',len(hechos)); assert len(hechos)>=142
open(p,'wb').write(b)
