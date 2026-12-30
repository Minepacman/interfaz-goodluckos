# Interfaz

A game launcher for [goodluckOS](https://github.com/CodeZombie/goodluckOS) (GA36-MB / R36S clones with an Allwinner A33) with seven visual styles to pick from. It lives entirely on the HOME partition, and Puppy stays one step away.

*Español: las instrucciones completas están en [paquete/LEEME.txt](paquete/LEEME.txt).*

> The menus are in **Spanish** only for now.

| | |
|---|---|
| ![Steam-like style](capturas/steam.png) | ![DS-like style](capturas/ds.png) |
| ![Switch-like style](capturas/sw.png) | ![Wii-like style](capturas/wii.png) |
| ![PlayStation-like style](capturas/ps.png) | ![Xbox 360-like style](capturas/x360.png) |
| ![Classic Xbox-like style](capturas/xbox.png) | ![Style picker](capturas/selector.png) |

## Features

- Seven styles, switched at any time with **SELECT + X**. The eighth option is the original Puppy.
- Shows the same games as Puppy: `.puppy` entries, ROM folders, ports, installed apps and the TF-2 card. Games are opened through `appctl`, exactly as Puppy does.
- Favorites, recents, a single list with everything, and launch-on-boot.
- Rereads the library by itself when files change. If the card can't be read, it keeps the last good list.
- Nothing is redrawn while idle.
- Falls back to Puppy if it is missing, crashes three times in a row or doesn't draw anything within 20 seconds.
- If the menu hangs for 12 seconds, it writes where it got stuck to `.config/interfaz/congelado.log` and closes itself, so goodluckOS opens it again.
- Optional artwork per game (the package includes none; see `LEEME.txt`).

## Install

1. Turn the console off and put its card (TF-1) in a computer.
2. Download the zip from [Releases](../../releases/latest) and extract it into the root of the HOME partition, including the hidden `.local` folder. The only existing file it replaces is `.local/launcher.sh`, and a copy of the original comes along as `.local/launcher.puppy.sh`.
3. Put the card back and turn the console on. Pick a style.

**Going back to Puppy:** choose "Puppy (original)" in the style picker, hold L2 + R2 while the menu loads (one time only), or create an empty file called `usar_puppy.txt` in the root of HOME. To uninstall, copy `.local/launcher.puppy.sh` over `.local/launcher.sh`.

## Tested on

One GA36-MB V1.2 (A33) with goodluckOS 0.2.1. Reports from other units are welcome.

## Build

```sh
podman build -t interfaz-build contenedor     # or docker
podman run --rm -v "$PWD":/w -w /w interfaz-build make
./empaqueta.sh                                 # leaves the files for HOME in paquete/
```

It is C++17 with SDL2, SDL2_image and SDL2_ttf, and uses the libraries and font that goodluckOS already ships.

## License

MIT, see [LICENSE](LICENSE).

The styles are original drawings inspired by the menus of those consoles. They contain no logos, fonts, images or sounds from them. This project is not affiliated with Sony, Nintendo, Microsoft or Valve; the names belong to their owners. The screenshots show placeholder entries for free software; those games are not included.
