#!/bin/bash
# foto.sh nombre
rm -f /tmp/ps4/lista.ppm; touch /tmp/ps4/foto; for i in $(seq 60); do [ -f /tmp/ps4/lista.ppm ] && break; sleep .25; done; sleep .2; convert /tmp/ps4/lista.ppm -resize 960x /tmp/ps4/$1.jpg
