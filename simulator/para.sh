#!/bin/bash
# cierra solo los procesos del simulador que abri aca
P=$(for p in $(pgrep -x ps4run); do case "$(readlink /proc/$p/exe)" in /home/claude/ps4run/ps4run*) true;; *) false;; esac && echo $p; done)
[ -n "$P" ] && kill -9 $P; sleep .5; exit 0
