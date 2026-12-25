#!/bin/bash
# menuprueba.sh elf vueltas: cambia de perfil muchas veces
cd /home/claude/ps4run; ./para.sh; sleep .5; echo 0 > /tmp/ps4/botones; (./corre.sh $1 900 >/dev/null 2>&1 &); sleep ${E:-6}; ./boton.sh 4000; sleep ${S:-20}; ./boton.sh 100000
for i in $(seq $2); do pgrep -x ps4run >/dev/null || break; ./boton.sh 20 20 80 20 20; done; ./boton.sh 2000; sleep 1; grep -a "DEPURA" -A2 /tmp/ps4/data/openmw/ps4.log | cut -c1-400 | head -${3:-40}; pgrep -x ps4run > /dev/null && echo VIVO || grep -a "CAIDA\|PILA" /tmp/ps4/salida.log
