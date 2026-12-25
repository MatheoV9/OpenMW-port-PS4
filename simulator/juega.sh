#!/bin/bash
# juega.sh segundos nombre : abre, Jugar, espera y saca foto
cd /home/claude/ps4run; ./para.sh; sleep .5; echo 0 > /tmp/ps4/botones; (./corre.sh /tmp/t.elf 900 >/dev/null 2>&1 &); sleep 5; ./boton.sh 4000; sleep $1; ./foto.sh $2; grep -vE "sin imitar|cuadro" /tmp/ps4/salida.log | cut -c1-300| tail -${3:-20}; grep cuadro /tmp/ps4/salida.log | tail -1;  sed -n '/lanzador\] escala/,$p' /tmp/ps4/data/openmw/ps4.log | cut -c1-250 | tail -${4:-60}; cat /tmp/ps4/data/openmw/cierre.log 2>/dev/null | head -5
