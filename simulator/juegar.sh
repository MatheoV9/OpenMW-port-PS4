#!/bin/bash
# juegar.sh segundos [elf]: Piglet real, entra al mundo de prueba
cd /home/claude/ps4run; ./para.sh; sleep .5; echo 0 > /tmp/ps4/botones; (REAL=1 ./corre.sh ${2:-/tmp/t.elf} 900 >/dev/null 2>&1 &); sleep 6; ./boton.sh 4000; sleep $1
