#!/bin/bash
# activa.sh : abre el lanzador una vez para que anote los mods de RAIZ y los deja todos activos
cd /home/claude/ps4run; ./para.sh; echo 0 > /tmp/ps4/botones; (./corre.sh /tmp/t.elf 60 >/dev/null 2>&1 &); sleep 6; ./boton.sh 800; ./foto.sh mods; ./boton.sh 1000; sleep 1; ./para.sh; sed -i 's/^mod=0/mod=1/' $RAIZ/data/openmw/config/lanzador.cfg; grep "^mod\|^plugin" $RAIZ/data/openmw/config/lanzador.cfg
