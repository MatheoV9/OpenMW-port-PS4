cd /home/claude/ps4run; export RAIZ=/tmp/ps4
./menu.sh /tmp/t.elf 28; ./boton.sh 8; sleep 1; ./foto.sh q1; ./boton.sh 8 ; sleep 1;  ./boton.sh 8; sleep 1; ./foto.sh q2; convert /tmp/ps4/q1.jpg /tmp/ps4/q2.jpg +append -resize 700x /tmp/ps4/$1.jpg
