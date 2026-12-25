#!/bin/bash
# compila removeall.cpp con las mismas opciones que ps4main.cpp
cd /home/claude/mw/b18/openmw; ninja -t commands openmw | grep 'ps4main.cpp.o -c' | sed -E 's# -MD -MT [^ ]+ -MF [^ ]+# #; s#-o [^ ]*ps4main.cpp.o#-o /home/claude/mw/rt/removeall.o#; s#-c [^ ]*ps4main.cpp#-c /home/claude/mw/rt/removeall.cpp#' | bash
