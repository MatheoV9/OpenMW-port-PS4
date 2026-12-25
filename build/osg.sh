#!/bin/bash
# recompila OSG y copia solo las bibliotecas (sin tocar encabezados, para no recompilar todo OpenMW)
cd /home/claude/mw/b18/osg && nice -n 5 ninja -j2 > /tmp/osg.log 2>&1; echo "ninja $?" >> /tmp/osg.log; for f in $(find . -name 'lib*.a'); do n=$(basename $f); d=$(find /home/claude/mw/p18/lib -name $n | head -1); [ -n "$d" ] && cmp -s $f $d || { [ -n "$d" ] && cp $f $d; }; done; echo listo >> /tmp/osg.log
