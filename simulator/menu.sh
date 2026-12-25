#!/bin/bash
# menu.sh : abre el juego sin saltear el menu principal (RAIZ con openmw.cfg sin skip-menu)
cd /home/claude/ps4run; ./para.sh; echo 0 > /tmp/ps4/botones; (${M2:-./corre.sh} ${1:-/tmp/t.elf} 1800 >/dev/null 2>&1 &); sleep 6; ./boton.sh 4000; sleep ${2:-14}
