#!/bin/bash
# Enlazador para "configure": hace un ELF de PS4 de verdad, asi las pruebas de funciones no mienten.
OO=/home/claude/oo-src; a=(); while [ $# -gt 0 ]; do case "$1" in -o) o=$2; shift;; -Wl,*|-pthread|--target=*|-f*|-O*|-m*|-lpthread|-lm|-ldl) ;; *) a+=("$1");; esac; shift; done
exec ld.lld -m elf_x86_64 -pie --script $OO/link.x --eh-frame-hdr -o "$o" $OO/lib/crt1.o "${a[@]}" -L$OO/lib --start-group -lc++ -lc --end-group -lkernel
