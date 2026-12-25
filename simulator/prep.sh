#!/bin/bash
# deja el ELF recien compilado listo para el simulador
llvm-strip --strip-debug -o /tmp/t.elf /home/claude/mw/b18/openmw/openmw.elf && python3 /home/claude/mw/pkg/nombres.py /tmp/t.elf
