#!/bin/bash
# boton.sh hex...: pulsa y suelta
for b in "$@"; do echo $b > /tmp/ps4/botones; sleep .35; echo 0 > /tmp/ps4/botones; sleep .35; done
