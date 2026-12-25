#!/bin/bash
cd /home/claude/mw; rm -f src/gl4es/lib/libGL.a; cmake --build build/gl4es 2>&1 | grep -E "error|warning: imp" -A3; cp src/gl4es/lib/libGL.a p18/lib/libGL4ES.a
