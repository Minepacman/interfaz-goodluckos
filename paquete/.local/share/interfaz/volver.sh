#!/bin/sh
# Lo abre Puppy desde Sistema > "Cambiar interfaz".
# Olvida que se eligio Puppy; al terminar, appd reinicia el lanzador y la Interfaz
# muestra otra vez el selector de estilos.
CONF=/home/player/.config/interfaz/ajustes.ini
if [ -f "$CONF" ]; then
    grep -v '^interfaz=' "$CONF" >"$CONF.tmp"
    mv "$CONF.tmp" "$CONF"
fi
rm -f /dev/shm/interfaz_fallos
exit 0
