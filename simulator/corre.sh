#!/bin/bash
# corre.sh elf segundos
PS4ROOT=${RAIZ:-/tmp/ps4} PS4APP=/home/claude/mw/pkg EGL_PLATFORM=surfaceless timeout ${2:-30} /home/claude/ps4run/ps4run $1 > /tmp/ps4/salida.log 2>&1; echo "fin $?" >> /tmp/ps4/salida.log
