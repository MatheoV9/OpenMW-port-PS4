#!/bin/bash
# recompila sdl, osg opcional, y openmw; deja listo el ELF del simulador
cd /home/claude/mw; ninja -C b18/sdl2 install 2>&1 | grep -E "error:|FAILED" -A3; rm -f b18/openmw/openmw.elf; ninja -C b18/openmw openmw 2>&1 | grep -E "error|Linking.*exec" -A6; /home/claude/ps4run/prep.sh; S=$(llvm-readelf -lW /tmp/t.elf | awk '/TLS/{print $6}'); TLSN=$S /home/claude/ps4run/haz.sh
