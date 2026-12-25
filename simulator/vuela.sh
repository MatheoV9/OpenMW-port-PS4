#!/bin/bash
# vuela.sh vueltas [elf]: va y viene volando por la ciudad (RAIZ con script tcl)
cd /home/claude/ps4run; ./juegar.sh 12 ${2:-/tmp/t.elf}; for i in $(seq $1); do echo "0 128 $((i%2*255)) 128 128" > /tmp/ps4/botones; sleep 3.7;  echo "0 128 128 200 128" > /tmp/ps4/botones; sleep .4; done; echo 0 > /tmp/ps4/botones; grep -a "fps\]" $RAIZ/data/openmw/ps4.log | sed 's/dibujos.*video/video/' | cut -c1-260; grep -a "PIG\]\|CAIDA" /tmp/ps4/salida.log | sort | uniq -c | sort -rn | head -5
