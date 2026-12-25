#!/bin/bash
# dep.sh nombre carpeta [opciones cmake]
n=$1; s=$2; shift 2; R=/home/claude/mw; export OO_PS4_TOOLCHAIN=/home/claude/oo18; L=$R/b18/$n.log
[ -f $R/b18/$n/.done ] && { echo "$n ya estaba"; exit; }
mkdir -p $R/b18/$n
( cmake -G Ninja -S $s -B $R/b18/$n -DCMAKE_TOOLCHAIN_FILE=$R/cmake/ps4-18.cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$R/p18 -DBUILD_SHARED_LIBS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 "$@" && cmake --build $R/b18/$n && cmake --install $R/b18/$n ) > $L 2>&1
if [ $? = 0 ]; then touch $R/b18/$n/.done; echo "$n OK"; else echo "$n FALLO"; grep -E 'error|Error' $L | sort -u | head -${ERR:-8}; fi
