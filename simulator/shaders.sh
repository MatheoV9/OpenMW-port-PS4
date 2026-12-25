#!/bin/bash
# genera el cache de shaders con el compilador real de la consola, para muchas combinaciones de opciones
cd /home/claude/ps4run; export RAIZ=/tmp/ps4m; C=/tmp/ps4m/data/openmw/config; S=/tmp/ps4m/data/openmw/cache/shaders; [ "$1" = limpiar ] && { find $S -type f -delete; shift; }
va() { n=$1; shift; rm -f $C/settings.cfg $C/hilos-probando; python3 - "$@" <<'P'
import sys
d={}
for a in sys.argv[1:]:
    s,r=a.split('/',1); d.setdefault(s,[]).append(r.replace('=',' = ',1))
open('/tmp/ps4m/data/openmw/config/settings.cfg','w').write('\n'.join(f'[{s}]\n'+'\n'.join(v) for s,v in d.items())+'\n')
P
 a=$(ls $S | wc -l); ./juegar.sh 9 > /dev/null 2>&1; ./boton.sh 100000 20; sleep 2; ./boton.sh 20; sleep 1.5; ./boton.sh 20 20 20 2000; sleep .5; echo "$n: $a -> $(ls $S | wc -l) $(grep -ac 'CAIDA' /tmp/ps4/salida.log) $(grep -a '\[fps\]' /tmp/ps4m/data/openmw/ps4.log | tail -1 | cut -c1-60)"; ./para.sh; sleep .3; }
SO="Shadows/enable shadows=true Shadows/actor shadows=true Shadows/player shadows=true"
IFS=$'\n'
va base
va refraccion "Water/shader=true" "Water/refraction=true"
va sombras-personajes "Shadows/enable shadows=true" "Shadows/actor shadows=true" "Shadows/player shadows=true"
va sombras-todo "Shadows/enable shadows=true" "Shadows/actor shadows=true" "Shadows/player shadows=true" "Shadows/object shadows=true" "Shadows/terrain shadows=true"
va radial "Fog/radial fog=true"
va radial-cielo "Fog/radial fog=true" "Fog/sky blending=true"
va exponencial "Fog/exponential fog=true" "Fog/radial fog=true" "Fog/sky blending=true"
va suaves "Shaders/soft particles=true"
va posproc "Post Processing/enabled=true" "Post Processing/chain=bloomlinear,adjustments"
va mapas "Shaders/auto use object normal maps=true" "Shaders/auto use object specular maps=true" "Shaders/auto use terrain normal maps=true" "Shaders/auto use terrain specular maps=true"
va sinjuntar "Terrain/distant terrain=false" "Terrain/object paging active grid=false"
va luces16 "Shaders/max lights=16"
va calidad-todo "Shadows/enable shadows=true" "Shadows/actor shadows=true" "Shadows/player shadows=true" "Shadows/object shadows=true" "Shadows/terrain shadows=true" "Water/shader=true" "Water/refraction=true" "Shaders/force per pixel lighting=true"
du -sh $S
