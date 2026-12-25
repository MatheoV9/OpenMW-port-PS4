#!/bin/bash
# Downloads each original project at its exact commit, applies its patch and adds the new files from src/.
# Baja cada proyecto original en su commit exacto, le aplica su parche y agrega los archivos nuevos de src/.
#   build/fetch.sh destination [name...]      (no names: everything / sin nombres: todo)
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd); D=${1:?missing destination folder / falta la carpeta destino}; shift; mkdir -p "$D"; D=$(cd "$D" && pwd)
grep -v '^#' "$HERE/sources.txt" | while read -r n url c p; do
    [ $# -gt 0 ] && ! printf '%s\n' "$@" | grep -qx "$n" && continue
    [ -d "$D/$n/.git" ] && { echo "$n: already there / ya estaba"; continue; }
    git init -q "$D/$n"; git -C "$D/$n" remote add origin "$url"
    git -C "$D/$n" fetch -q --depth 1 origin "$c"; git -C "$D/$n" checkout -q FETCH_HEAD
    [ "$n" = boost ] && git -C "$D/$n" submodule -q update --init --depth 1 libs/filesystem libs/geometry libs/iostreams libs/program_options libs/random libs/system
    if [ "$p" != - ]; then
        git -C "$D/$n" apply --whitespace=nowarn "$HERE/patches/$p"
        s="$HERE/src/${p%.patch}"; [ -d "$s" ] && cp -r "$s/." "$D/$n/"
    fi
    echo "$n: ok"
done
