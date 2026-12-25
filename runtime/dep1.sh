#!/bin/bash
cd /home/claude/mw/rt; OO=/home/claude/oo18; clang --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -fno-builtin -fno-omit-frame-pointer -DDEPURA -march=btver2 -D__PS4__ -D_BSD_SOURCE -D_GNU_SOURCE -isysroot $OO -include /home/claude/ps4common/ps4_fixups.h -isystem $OO/include -c rapido.c -o rapido-dep.o 2>&1 | grep -E "error"; /home/claude/mw/dep.sh
