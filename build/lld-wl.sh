#!/bin/bash
# Traduce opciones "-Wl,x" al formato de ld.lld
a=(); for x in "$@"; do case "$x" in -Wl,*) IFS=, read -ra p <<< "${x#-Wl,}"; a+=("${p[@]}");; -pthread|-lpthread) ;; *) a+=("$x");; esac; done
[ -n "$SINRELRO" ] && a+=(-z norelro)
exec /usr/lib/llvm-18/bin/ld.lld "${a[@]}"
