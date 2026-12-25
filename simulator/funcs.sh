prueba () 
{ 
    cp /tmp/ps4/ciudad.base $C/settings.cfg;
    python3 - "$@" <<'E'
import sys,configparser
p='/tmp/ps4c/data/openmw/config/settings.cfg'; c=configparser.ConfigParser(); c.optionxform=str; c.read(p)
for a in sys.argv[1:]:
    s,r=a.split('/',1); k,v=r.split('=',1)
    if not c.has_section(s): c.add_section(s)
    c.set(s,k,v)
c.write(open(p,'w'))
E

}
C=/tmp/ps4c/data/openmw/config; export RAIZ=/tmp/ps4c; cd /home/claude/ps4run; hil(){ sed -i "s/hilos=.*/hilos=$1/" $C/lanzador.cfg; }
med () 
{ 
    CADA=100 ./juegar.sh ${T:-70};
    echo "$1: $(grep -a "\[real\] cuadro" /tmp/ps4/salida.log | tail -1) mem $(ps -C ps4run -o rss=)";
    ./para.sh;
    sleep .5
}
perf_ () 
{ 
    PERFIL=1 ./juegar.sh ${T:-45};
    touch /tmp/ps4/medir;
    sleep 14;
    rm /tmp/ps4/medir;
    sleep 1;
    ./para.sh;
    python3 perfil.py /home/claude/mw/b18/openmw/openmw.elf ${1:-40}
}
hilosuso () 
{ 
    P=$(pgrep -x ps4run);
    function F () 
    { 
        for t in /proc/$P/task/*;
        do
            echo "$(basename $t) $(awk '{print $14+$15}' $t/stat)";
        done
    };
    F > /tmp/h1;
    A=$(grep -a "\[real\] cuadro" /tmp/ps4/salida.log | tail -1 | grep -o "cuadro [0-9]*" | cut -d' ' -f2);
    sleep 10;
    F > /tmp/h2;
    B=$(grep -a "\[real\] cuadro" /tmp/ps4/salida.log | tail -1 | grep -o "cuadro [0-9]*" | cut -d' ' -f2);
    join /tmp/h1 /tmp/h2 | awk -v n=$((B-A)) '{d=$3-$2; if (d>20) printf "hilo %s: %.2f ms/cuadro (%d%%)\n",$1,d*10/n,d/10}';
    echo "cuadros $((B-A)) en 10 s"
}
perf2(){ PERFIL=1 CADA=50 ./juegar.sh ${T:-45}; P=$(pgrep -x ps4run); X=$(for t in /proc/$P/task/*; do echo "$(awk '{print $14+$15}' $t/stat) $(basename $t)"; done | sort -rn | head -${2:-1} | tail -1 | cut -d' ' -f2); echo $X > /tmp/ps4/medir; sleep 14; rm /tmp/ps4/medir; sleep 1; ./para.sh; python3 perfil.py /home/claude/mw/b18/openmw/openmw.elf ${1:-40}; }
