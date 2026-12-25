#!/bin/bash
# Actualiza el repo con el codigo propio y los parches. / Refreshes the repo with our own code and the patches.
# exporta.sh /ruta/al/repo
set -e
R=${1:?repo}; MW=/home/claude/mw; S=$MW/src; PR=/home/claude/ps4run; cd "$R"
rm -rf src; mkdir -p src
for p in openmw sdl2 gl4es osg boost icu llvm18:libcxx18 sqlite zlib arch/libarchive:libarchive; do
    d=${p%%:*}; n=${p##*:}; n=${n##*/}; git -C $S/$d add -N .
    git -C $S/$d diff --binary --diff-filter=a > patches/$n.patch
    git -C $S/$d diff --diff-filter=A --name-only | while read -r f; do mkdir -p "src/$n/$(dirname "$f")"; cp "$S/$d/$f" "src/$n/$f"; done
done
for f in runtime/*.*; do b=$(basename $f); for o in $MW/rt/$b /home/claude/ps4common/$b; do [ -f $o ] && cp $o $f; done; done
for f in pkg/*; do [ -f $MW/$f ] && cp $MW/$f $f; done
for f in simulator/*; do b=$(basename $f); [ -f $PR/$b ] && cp $PR/$b $f; done
for f in build/*; do b=$(basename $f); [ -f $MW/$b ] && cp $MW/$b $f; done
true
