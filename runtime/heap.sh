#!/bin/bash
# compila la reserva de memoria (y con "chico" deja /tmp/c.elf con una arena de 384 MB, para probar las extra)
cd /home/claude/mw/rt; OO=/home/claude/oo18; F="--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -fno-builtin -march=btver2 -D__PS4__ -D_BSD_SOURCE -D_GNU_SOURCE -isysroot $OO -include /home/claude/ps4common/ps4_fixups.h -isystem $OO/include"
clang $F -c /home/claude/ps4common/ps4_heap.c -o heap.o || exit 1
[ "$1" = chico ] || exit 0
sed 's/#define PS4_SYSTEM_ARENA_SIZE (1024ULL/#define PS4_SYSTEM_ARENA_SIZE (384ULL/' /home/claude/ps4common/ps4_heap.c > /tmp/heapchico.c; clang $F -c /tmp/heapchico.c -o /tmp/heapchico.o || exit 1
cd /home/claude/mw/b18/openmw; C=$(ninja -t commands openmw | tail -1 | sed 's#-o openmw.elf#-o /tmp/c0.elf#; s#/home/claude/mw/rt/heap.o#/tmp/heapchico.o#'); bash -c "$C" && llvm-strip --strip-debug -o /tmp/c.elf /tmp/c0.elf && python3 /home/claude/mw/pkg/nombres.py /tmp/c.elf; rm -f /tmp/c0.elf
