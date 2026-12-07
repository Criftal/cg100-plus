# Developing

For the fx-CG100: OS 02.20, MPM 1.1 (`mpm.bin` built from the MPM source).
Hardware background: the cgdoom-cg100 docs (PLATFORM.md, DEVELOPMENT.md).

    cgos/          CG100+ (src, assets, simulator, screen tests)
    lib/           the shared base every add-in is built on (lib/cg.h is the manual)
    lib/tlb/       code-page protection, copied from CGDoom by lib/tlb/port.py (GPL-2.0)
    lib/fonts/     four fonts as PNG grids, made by tools/mkfont.py
    tools/         mkfont.py (TTF -> font), get-toolchain.sh, get-os-image.py (the simulator's OS image)

## Build

    ./build.sh cgos                 # -> cgos/CGOS.g3a

Toolchain: the cgdoom-cg100 toolchain (sh-elf-gcc 16.2, fxSDK, the CG100 gint fork). On Linux x86_64,
`tools/get-toolchain.sh` downloads it prebuilt. Rules and checks for changes: ../AGENTS.md.

## The simulator's OS image

The simulator (`cgos/sim/build.sh`, then `cgos/sim/build/sim`) draws with Casio's own fonts, read from the
OS 02.20 image. That image can't be published, but `tools/get-os-image.py` takes it out of CASIO's free updater
(Python 3, nothing else; the .exe is only read, never run, on any OS):

    curl -L -o cg100-update.exe 'https://tiplanet.org/modules/archives/download.php?id=5369537'
    python3 tools/get-os-image.py cg100-update.exe ~/os-2.20.bin
    export CG100_OS=~/os-2.20.bin
    cgos/sim/build.sh && SIM_APP=os cgos/sim/build/sim HOME 1 1 PLUS 2 EXE > out.ppm

The updater is CASIO's "fx-CG100 OS Ver.2.20 Update.exe" (12,958,432 bytes; TI-Planet keeps a copy, or get it
from CASIO's site). The script checks the image's SHA-256 (1413bb39...) and says OK.

## Put it on the calculator

    cg100-push cgos/CGOS.g3a
    cg100-rm Old.g3a

Calculator plugged in, USB flash drive mode. Both copy/delete, sync and eject.
Then HOME, TOOLS, pick the add-in, EXE.

## Drive a running add-in from the laptop

    cg100-remote shot                    # screenshot of the calculator -> PNG path
    cg100-remote DOWN DOWN OK shot=x.png # press keys in turn, then a screenshot
    cg100-remote hold=RIGHT:800 wait=500 # hold a key, pause
    cg100-remote keys                    # the key names

Works in every add-in built on the base while it runs with the cable in (cg_init() opens
the link; DEL at launch or `cg_remote = false` skips it). It cannot start an add-in or copy
a new build: launching (HOME, TOOLS, EXE) and USB flash drive mode are still done by hand.

## What the base gives an add-in (lib/cg.h)

- `cg_init()` / `cg_quit()`: calculator check, code-page protection, a millisecond clock.
- Keys: `keys_update()` once a frame, then `key_down`, `key_pressed`, `key_released`,
  `key_repeat`; `key_wait()` for menus.
- Text: `font_s`, `font_m`, `font_l`, `font_mono` with Greek and maths symbols;
  `text`, `text_center`, `text_right`, `text_wrap`.
- Screens: `ui_frame`, `ui_hint`, `ui_menu`, `ui_message`, `ui_confirm`.
- Files: `file_read`, `file_write`, `file_size`, `file_delete`; `save_read` / `save_write`
  with a checksum.
- Images: put a PNG in the add-in's `assets/`, list it under `ASSETS` in `CMakeLists.txt`,
  declare `extern bopti_image_t img_<name>;`, draw with `dimage` / `dsubimage` (gint).
  1-bit transparency.
- Emergency exit from any add-in: hold SHIFT + 7 + 3 + AC for 2 s.
- Safe start: hold DEL while launching (no page pinning).

## Rules that differ from fx-CG50 guides

- Old fx-CG50 `.g3a` files do not run. Only add-ins built with this gint fork do.
- Quit by returning from `main()`. Never `gint_osmenu()`, `gint_poweroff()`,
  `gint_set_quit_handler()`, and never gint's `getkey()` / `keydown()`.
- Screen 396 x 224, colours RGB565: `C_RGB(r, g, b)`, each 0-31.
- Keep big arrays out of globals: static data shares 512 KiB with gint. `malloc` them
  (about 6 MiB free).
- File calls hand control to the OS: never per frame. Redraw the whole screen afterwards.
- 16/32-bit reads from odd addresses crash (address error).
- Binary limit 2 MiB. File names 8.3.

