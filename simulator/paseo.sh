#!/bin/bash
# paseo.sh elf segundos : camina, gira, salta, abre menus y cambia graficos al azar con el Piglet real (o Mesa con M=1)
cd /home/claude/ps4run; ./para.sh; sleep .5; echo 0 > /tmp/ps4/botones; ( { [ "$M" = 1 ] || export REAL=1; } ; ./corre.sh $1 1800 >/dev/null 2>&1 & ); sleep ${E:-7}; ./boton.sh 4000; sleep ${S:-8}; F=$((SECONDS+$2)); RANDOM=${SEM:-5}
p() { echo "$*" > /tmp/ps4/botones; }
while [ $SECONDS -lt $F ] && pgrep -x ps4run > /dev/null; do
 for i in 1 2 3; do p 0 128 $((i%2*255)) 128 128; sleep 2; p 0 128 128 $((RANDOM%256)) 128; sleep .4; done
 case $((RANDOM%8)) in 0) ./boton.sh 2000; sleep .5; ./boton.sh 2000;; 1) ./boton.sh 8; sleep .5; ./boton.sh 2000;; 2) ./boton.sh 8000;; 3) ./boton.sh 1000;; 4) ./boton.sh 100000 20 2000;; 5) ./boton.sh 100000 80 2000;; 6) ./boton.sh 4000 4000;; 7) ./boton.sh 6 40 20 100000;; esac; done
p 0; sleep .5; pgrep -x ps4run >/dev/null && echo VIVO || grep -a "CAIDA\|PILA" /tmp/ps4/salida.log; L=$RAIZ/data/openmw/ps4.log; grep -ac "Loading cell" $L; grep -a "\[fps\]" $L | tail -3; grep -a DEPURA -A2 $L | cut -c1-300| head -20; grep -a "Error\|error\| E\]" $L | grep -v "Failed to open image" | sort | uniq -c | sort -rn | cut -c1-200 | head -8
