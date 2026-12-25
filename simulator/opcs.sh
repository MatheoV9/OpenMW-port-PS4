#!/bin/bash
# opcs.sh : abre Opciones en el mundo de prueba
cd /home/claude/ps4run; ./menu.sh /tmp/t.elf ${1:-28}; ./boton.sh 8 40 40 40 40 4000; sleep 1
