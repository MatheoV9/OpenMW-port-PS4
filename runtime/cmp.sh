#!/bin/bash
# compila un .c de rt
cd /home/claude/mw/rt; OO=/home/claude/oo18; for f in "$@"; do X=""; [ $f = rapido ] && X=-fno-builtin; clang --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 $X -march=btver2 -D__PS4__ -D_BSD_SOURCE -D_GNU_SOURCE -isysroot $OO -include /home/claude/ps4common/ps4_fixups.h -isystem $OO/include -c $f.c -o $f.o || exit 1; done
