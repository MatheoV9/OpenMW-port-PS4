#!/bin/bash
cd /home/claude/ps4run; S=$(llvm-readelf -lW /tmp/t.elf | awk '/TLS/{print $6}'); gcc -O1 -g -w -DTLSN=${TLSN:-$S} -DCONN=76 -fno-stack-protector -rdynamic ps4run.c reales.c banco.c banco2.c cuenta.c -o ps4run -lEGL -ldl -lpthread -lm
