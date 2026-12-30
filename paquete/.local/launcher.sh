#!/bin/sh
# launcher.sh: lo que appd (appctl) arranca como lanzador de goodluckOS.
#
# Abre la Interfaz (estilos PlayStation y Switch). Si algo falla, abre Puppy, el lanzador
# original, para que la consola nunca se quede sin menu:
#   - falta el programa, o se eligio "Puppy (original)" en el selector;
#   - existe el fichero usar_puppy.txt en la raiz de HOME (se puede crear desde un PC);
#   - se mantienen pulsados L2 + R2 mientras arranca el menu;
#   - la Interfaz se cierra con error 3 veces seguidas, o no llega a pintar nada en 20 s.
# appd vuelve a ejecutar este guion cada vez que termina (por ejemplo al salir de un juego).

PUPPY=/usr/bin/puppy
DIR=/home/player/.local/share/interfaz
[ -n "$INTERFAZ_APP" ] && DIR=/home/player/apps/Interfaz      # instalada como app: ver app/activar.sh
BIN=$DIR/interfaz
CONF=/home/player/.config/interfaz/ajustes.ini
TMP=/dev/shm
FALLOS=$TMP/interfaz_fallos
VIVA=$TMP/interfaz_viva
ABIERTA=$TMP/interfaz_abierta

puppy() {
    echo "launcher.sh: se abre Puppy ($1)"
    rm -f "$ABIERTA"      # como app, no vuelve hasta que se abra otra vez
    exec "$PUPPY"
}

[ -e /home/player/usar_puppy.txt ] && puppy "existe usar_puppy.txt"
[ -f "$BIN" ] || puppy "falta $BIN"
grep -q '^interfaz=puppy' "$CONF" 2>/dev/null && puppy "elegido en el selector"

# L2 + R2 pulsados: Puppy solo por esta vez.
pulsado() {
    for ev in /sys/class/input/event*; do
        [ "$(cat "$ev/device/name" 2>/dev/null)" = "GA36-MB Gamepad" ] || continue
        evtest --query "/dev/input/${ev##*/}" EV_KEY "$1" >/dev/null 2>&1
        [ $? -eq 10 ] && return 0
    done
    return 1
}
if command -v evtest >/dev/null 2>&1 && pulsado BTN_TL2 && pulsado BTN_TR2; then
    puppy "L2 + R2 pulsados"
fi

n=$(cat "$FALLOS" 2>/dev/null)
case $n in ''|*[!0-9]*) n=0 ;; esac
[ "$n" -ge 3 ] && puppy "la Interfaz fallo $n veces"

segundos() { read -r up _ </proc/uptime; echo "${up%%.*}"; }

rm -f "$VIVA"
t0=$(segundos)
"$BIN" &
pid=$!

# Vigilante: si la Interfaz no ha pintado su primera pantalla en 20 s, se la cierra.
(
    i=0
    while [ "$i" -lt 20 ]; do
        sleep 1
        i=$((i + 1))
        [ -e "$VIVA" ] && exit 0
        kill -0 "$pid" 2>/dev/null || exit 0
    done
    echo "launcher.sh: la Interfaz no responde, se cierra"
    kill -9 "$pid" 2>/dev/null
) &
vigilante=$!

wait "$pid"
rc=$?
kill "$vigilante" 2>/dev/null
duracion=$(( $(segundos) - t0 ))

[ "$rc" -eq 42 ] && puppy "elegido en el selector, o START + SELECT"

if [ "$rc" -ne 0 ]; then
    # Cierre con error: se olvida la posicion guardada (por si era la causa) y se cuenta el fallo.
    # Si la cerro su vigilante por congelarse, el detalle esta en .config/interfaz/congelado.log.
    rm -f "$TMP/interfaz_posicion"
    [ -f "$TMP/interfaz_congelada" ] && { echo "launcher.sh: se habia congelado"; rm -f "$TMP/interfaz_congelada"; }
    if [ "$duracion" -lt 60 ]; then n=$((n + 1)); else n=1; fi
    echo "$n" >"$FALLOS"
    echo "launcher.sh: la Interfaz termino con error $rc a los $duracion s (fallo $n de 3)"
    [ "$n" -ge 3 ] && puppy "la Interfaz fallo $n veces"
else
    rm -f "$FALLOS"
fi
exit "$rc"
