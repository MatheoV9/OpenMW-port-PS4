# junta los shaders compilados en openmw/shaders.bin
import os,struct
S='/home/claude/mw/shaders/'; o=b''
for f in sorted(os.listdir(S)):
    if f.endswith('.sb'):
        assert len(f)<=72; d=open(S+f,'rb').read(); assert 0<len(d)<1<<20; o+=f.encode().ljust(72,b'\0')+struct.pack('<I',len(d))+d
open('/home/claude/mw/pkg/openmw/shaders.bin','wb').write(o); print('shaders',len(o))
