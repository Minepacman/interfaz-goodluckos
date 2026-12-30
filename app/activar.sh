#!/bin/sh
# Lo abre Puppy desde Apps > "Interfaz". Deja una marca en memoria y termina; appd arranca entonces el
# lanzador, que es la Interfaz mientras exista la marca. Al salir de ella o al apagar, vuelve Puppy.
L=/home/player/.local/launcher.sh
CONF=/home/player/.config/interfaz/ajustes.ini
if ! grep -qs interfaz_abierta "$L"; then
    cat >"$L.nuevo" <<'FIN' || exit 1
#!/bin/sh
# La Interfaz (HOME/apps/Interfaz) mientras este abierta; si no, o si se desinstala, Puppy.
I=/home/player/apps/Interfaz/launcher.sh
if [ -e /dev/shm/interfaz_abierta ] && [ -f "$I" ]; then
    export INTERFAZ_APP=1
    exec sh "$I"
fi
exec /usr/bin/puppy
FIN
    chmod +x "$L.nuevo" 2>/dev/null      # en FAT ya lo es
    sync
    mv -f "$L.nuevo" "$L" || exit 1
    sync
fi
# Olvida que se eligio Puppy en el selector; si hay un estilo elegido, se conserva.
if grep -qs '^interfaz=puppy' "$CONF"; then
    grep -v '^interfaz=puppy' "$CONF" >"$CONF.tmp"
    mv -f "$CONF.tmp" "$CONF"
fi
rm -f /dev/shm/interfaz_fallos
: >/dev/shm/interfaz_abierta
exit 0
