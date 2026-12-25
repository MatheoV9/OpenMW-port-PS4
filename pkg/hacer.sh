#!/bin/bash
# Arma el pkg de OpenMW para PS4 (MXV9). / Builds the OpenMW pkg for PS4.
#   VER=01.07 ./hacer.sh                          pkg para compartir / pkg to share
#   VER=01.07 MODULOS=/carpeta ./hacer.sh         pkg propio con los .sprx de tu consola adentro, no se comparte
#                                                 / personal pkg with your own console's .sprx inside, not to be shared
set -e -o pipefail
cd "$(dirname "$0")"; MW=/home/claude/mw; OO=/home/claude/oo-src; [ -x $OO/bin/linux/create-fself ] || OO=/home/claude/oo18; B=$OO/bin/linux; export OO_PS4_TOOLCHAIN=/home/claude/oo18; P=$B/PkgTool.Core; SRC=/home/claude/test3d
VER=${VER:-01.00}; T=MXVN00003; CID=IV0000-${T}_00-MXV9OPENMW000000
rm -rf assets; mkdir -p sce_sys sce_module openmw
cp -r $SRC/sce_sys/about sce_sys/ 2>/dev/null || true; cp $SRC/sce_module/* sce_module/; if [ -n "$MODULOS" ]; then mkdir -p assets/misc; cp "$MODULOS"/libScePigletv2VSH.sprx "$MODULOS"/libSceShaccVSH.sprx assets/misc/; fi
python3 icono.py
llvm-strip --strip-debug -o app.elf $MW/b18/openmw/openmw.elf
python3 nombres.py app.elf
AUTH=$(sed -nE 's/^AUTHINFO *:= *"?([0-9A-Fa-f]+)"?.*/\1/p' $OO/samples/piglet/Makefile)
$B/create-fself -in=app.elf -out=app.oelf --eboot eboot.bin --paid 0x3800000000000035 --authinfo $AUTH
rsync -a --delete $MW/b18/openmw/resources openmw/ 2>/dev/null || cp -r $MW/b18/openmw/resources openmw/
cp $MW/b18/openmw/defaults.bin $MW/b18/openmw/gamecontrollerdb.txt openmw/
(sed -e '/^data-local/d;/^user-data/d;/^config=/d;/^resources=/d;/^data=/d;/^#/d' $MW/b18/openmw/openmw.cfg.install
 printf '%s\n' 'resources=/app0/openmw/resources' 'data=/app0/openmw/resources/vfs-mw' 'user-data=/data/openmw/userdata' 'data-local=/data/openmw/userdata/data' 'config=/data/openmw/auto' 'config=/data/openmw/config') > openmw/openmw.cfg
mkdir -p openmw/lanzador; cp $MW/lanz/fuente.bin openmw/lanzador/; cp settings.cfg openmw/settings.cfg; cp $MW/src/openmw/LICENSE openmw/LICENSE-OpenMW.txt; cp $MW/../ps4common/LICENSE-ps4-port.txt openmw/; cp $MW/src/gl4es/LICENSE openmw/LICENSE-gl4es.txt; cp $MW/src/arch/libarchive/COPYING openmw/LICENSE-libarchive.txt; cp $MW/src/arch/xz/COPYING.0BSD openmw/LICENSE-xz.txt; cp $MW/src/openmw/components/resource/bcdec-LICENSE openmw/LICENSE-bcdec.txt
python3 junta_shaders.py; S=sce_sys/param.sfo; $P sfo_new $S
i(){ $P sfo_setentry $S $1 --type Integer --maxsize 4 --value $2; }; u(){ $P sfo_setentry $S $1 --type Utf8 --maxsize $2 --value "$3"; }
i APP_TYPE 1; u APP_VER 8 $VER; i ATTRIBUTE 0; u CATEGORY 4 gde; u CONTENT_ID 48 $CID; i DOWNLOAD_DATA_SIZE 0; u FORMAT 4 obs
i SYSTEM_VER 1020; u TITLE 128 "OpenMW"; u TITLE_ID 12 $T; u VERSION 8 $VER
FILES=$(find eboot.bin sce_sys sce_module openmw $([ -d assets ] && echo assets) -type f | sort)
echo "$FILES" | grep -c . ; find openmw -name '* *' | grep . && exit 1
$B/create-gp4 -out pkg.gp4 --content-id=$CID --files "$(echo $FILES)"
python3 - <<'PY'
import os,re
g=open('pkg.gp4').read()
dirs=set()
for d in('assets','openmw'):
    for r,ds,fs in os.walk(d): dirs.add(r)
def tree(p):
    k=sorted(x for x in dirs if os.path.dirname(x)==p); 
    return ''.join(f'<dir targ_name="{os.path.basename(x)}">{tree(x)}</dir>' if tree(x) else f'<dir targ_name="{os.path.basename(x)}"/>' for x in k)
body=re.search(r'<rootdir>(.*?)</rootdir>',g,re.S).group(1)
print('carpetas de fabrica:',re.findall(r'targ_name="([^"]+)"',body))
import xml.etree.ElementTree as E
root=E.fromstring('<rootdir>'+body+'</rootdir>')
for x in list(root):
    if x.get('targ_name') in('assets','openmw'): root.remove(x)
new='<rootdir>'+''.join(E.tostring(x,'unicode') for x in root)+tree('')+'</rootdir>'
open('pkg.gp4','w').write(g.replace('<rootdir>'+body+'</rootdir>',new))
PY
$P pkg_build pkg.gp4 .
# Nombre final / final name: OpenMW-PS4-1.07.pkg, o / or OpenMW-PS4-1.07-completo.pkg con / with MODULOS
N=OpenMW-PS4-${VER#0}${MODULOS:+-completo}.pkg; mv -f $CID.pkg $N; ls -la $N
