#!/bin/bash
# azar.sh elf segundos : toca al azar dentro de la ventana Opciones (con el detector de memoria si es d.elf)
cd /home/claude/ps4run; ./para.sh; echo 0 > /tmp/ps4/botones; ( { [ "$M" = 1 ] || export REAL=1; }; ./corre.sh $1 1800 >/dev/null 2>&1 & ); sleep ${E:-7}; ./boton.sh 4000; sleep ${S:-12}; ./boton.sh 8 40 40 40 40 4000; sleep 1; F=$((SECONDS+$2)); RANDOM=${SEM:-3}; N=0
B=(40 40 40 40 10 20 20 80 4000 4000 4000 800 800 400 2000 1000 8000)
while [ $SECONDS -lt $F ] && pgrep -x ps4run >/dev/null; do b=${B[$((RANDOM%17))]}; echo $b > /tmp/ps4/botones; sleep .1; echo 0 > /tmp/ps4/botones; sleep .1; N=$((N+1)); [ $((N%60)) = 0 ] && { ./boton.sh 2000 2000 2000; sleep .3; ./boton.sh 8; ./boton.sh 40 40 40 40 4000; }; done
pgrep -x ps4run >/dev/null && echo "VIVO, $N toques" || { echo "CERRADO en $N"; grep -a "CAIDA\|PILA" /tmp/ps4/salida.log $RAIZ/data/openmw/ps4.log | head; }; grep -a DEPURA -A2 $RAIZ/data/openmw/ps4.log | cut -c1-300 | head; grep -a " E\]" $RAIZ/data/openmw/ps4.log | grep -v "Failed to open" | sort | uniq -c | sort -rn | cut -c1-200 | head -8
