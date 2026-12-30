#!/bin/bash
# Deja en paquete/ la carpeta lista para copiar a la particion HOME de la consola.
cd "$(dirname "$0")" || exit 1
[ -f build/interfaz ] || { echo "falta build/interfaz (ver README.md)"; exit 1; }
P=paquete/.local/share/interfaz
mkdir -p "$P"
cp build/interfaz "$P/interfaz"
cp LICENSE "$P/LICENSE"
chmod +x "$P/interfaz" "$P/volver.sh" paquete/.local/launcher.sh paquete/.local/launcher.puppy.sh
find paquete -type f | sort | while read -r f; do printf '%8d  %s\n' "$(stat -c %s "$f")" "$f"; done
