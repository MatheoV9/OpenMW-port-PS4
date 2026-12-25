#!/bin/bash
# enlaza una variante con el asignador de pruebas y la deja en /tmp/d.elf
cd /home/claude/mw/b18/openmw; C=$(ninja -t commands openmw | tail -1 | sed 's#-o openmw.elf#-o /tmp/dep0.elf#; s#/home/claude/mw/rt/rapido.o#/home/claude/mw/rt/rapido-dep.o#'); bash -c "$C" || exit 1
llvm-strip --strip-debug -o /tmp/d.elf /tmp/dep0.elf && python3 /home/claude/mw/pkg/nombres.py /tmp/d.elf
